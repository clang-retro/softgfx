/* object.c - the common part of the objects of retained mode, the lists
 * and the arrays.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* The IID of IUnknown. */
static const GUID rm_iid_unknown = {0x00000000, 0x0000, 0x0000,
                                    {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

/* Gives 1 when the GUIDs A and B are equal. */
int rm_guid_eq(const GUID *a, const GUID *b) {
  return a && b && memcmp(a, b, sizeof(GUID)) == 0;
}

/* Gives a copy of S in new memory. Gives NULL for a NULL S. */
char *rm_strdup(const char *s) {
  size_t n;
  char *d;
  if (!s)
    return NULL;
  n = strlen(s) + 1;
  d = (char *)malloc(n);
  if (d)
    memcpy(d, s, n);
  return d;
}

/* Makes a new object of KIND with one reference. When RM is not NULL, it adds the object to the list of RM and adds a reference to RM. */
void *rm_obj_new(rm_d3drm *rm, int kind, size_t size, size_t iface, const char *class_name,
                 void (*free_fn)(rm_obj *)) {
  rm_obj *o = (rm_obj *)calloc(1, size);
  if (!o)
    return NULL;
  o->kind = kind;
  o->refs = 1;
  o->iface = (char *)o + iface;
  o->class_name = class_name;
  o->free = free_fn;
  rm_set_vtbls(o);
  if (rm) {
    o->rm = rm;
    rm->hdr.refs++;
    o->all_next = rm->all;
    if (rm->all)
      rm->all->all_prev = o;
    rm->all = o;
  }
  return o;
}

/* Gives the object of an interface pointer, or NULL when it is not of KIND (RM_KIND_OBJ: any kind). */
rm_obj *rm_from(const void *iface, int kind) {
  const void *vtbl;
  int i;
  if (!iface)
    return NULL;
  vtbl = *(const void *const *)iface;
  for (i = 0; rm_vtbls[i].vtbl; i++)
    if (rm_vtbls[i].vtbl == vtbl) {
      if (kind != RM_KIND_OBJ && rm_vtbls[i].kind != kind)
        return NULL;
      return (rm_obj *)(void *)((char *)iface - rm_vtbls[i].offset);
    }
  return NULL;
}

/* Adds one reference to the object O. O can be NULL. */
void rm_ref(void *o) {
  if (o)
    ((rm_obj *)o)->refs++;
}

/* Removes one reference from the object O. O can be NULL. */
void rm_unref(void *o) {
  if (o)
    rm_obj_Release((rm_obj *)o);
}

/* Puts the object O in SLOT. It adds a reference to O and releases the old object. */
void rm_assign(void *slot, void *o) {
  void **s = (void **)slot;
  rm_ref(o);
  rm_unref(*s);
  *s = o;
}

/* ---- Lists ---- */

int rm_list_add(rm_list *l, void *o, int ref) {
  if (l->n == l->cap) {
    int cap = l->cap ? l->cap * 2 : 4;
    rm_obj **v = (rm_obj **)realloc(l->v, (size_t)cap * sizeof(*v));
    if (!v)
      return -1;
    l->v = v;
    l->cap = cap;
  }
  l->v[l->n++] = (rm_obj *)o;
  if (ref)
    rm_ref(o);
  return 0;
}

/* Gives the index of O in the list L, or -1. */
int rm_list_find(const rm_list *l, const void *o) {
  int i;
  for (i = 0; i < l->n; i++)
    if (l->v[i] == o)
      return i;
  return -1;
}

/* Removes item I from the list L. When REF is not 0, it releases the item. */
void rm_list_remove(rm_list *l, int i, int ref) {
  rm_obj *o;
  if (i < 0 || i >= l->n)
    return;
  o = l->v[i];
  memmove(&l->v[i], &l->v[i + 1], (size_t)(l->n - i - 1) * sizeof(l->v[0]));
  l->n--;
  if (ref)
    rm_unref(o);
}

/* Removes all items from the list L. When REF is not 0, it releases each item. */
void rm_list_clear(rm_list *l, int ref) {
  while (l->n > 0)
    rm_list_remove(l, l->n - 1, ref);
  free(l->v);
  l->v = NULL;
  l->cap = 0;
}

/* ---- Callbacks ---- */

int rm_cb_add(rm_cb **list, void (*fn)(void), void *arg, DWORD order) {
  rm_cb *c = (rm_cb *)malloc(sizeof(*c));
  rm_cb **p = list;
  if (!c)
    return -1;
  c->fn = fn;
  c->arg = arg;
  c->order = order;
  c->next = NULL;
  while (*p)
    p = &(*p)->next;
  *p = c;
  return 0;
}

/* Removes the callback FN with ARG from LIST. Gives 0, or -1 when it is not in the list. */
int rm_cb_del(rm_cb **list, void (*fn)(void), void *arg) {
  rm_cb **p;
  for (p = list; *p; p = &(*p)->next)
    if ((*p)->fn == fn && (*p)->arg == arg) {
      rm_cb *c = *p;
      *p = c->next;
      free(c);
      return 0;
    }
  return -1;
}

/* Removes all callbacks from LIST. */
void rm_cb_free(rm_cb **list) {
  while (*list) {
    rm_cb *c = *list;
    *list = c->next;
    free(c);
  }
}

/* ---- The methods of IUnknown and IDirect3DRMObject ---- */

/* Gives 1 when objects of a kind are visuals. */
static int is_visual(int kind) {
  return kind == RM_KIND_FRAME || kind == RM_KIND_MESH || kind == RM_KIND_MB ||
         kind == RM_KIND_TEX || kind == RM_KIND_UVIS || kind == RM_KIND_SHADOW ||
         kind == RM_KIND_CLIP || kind == RM_KIND_PMESH;
}

/* Finds the interface IID of the object O, adds a reference and puts it in OUT. */
HRESULT rm_query(rm_obj *o, const IID *iid, void **out) {
  int i;
  if (!out)
    return E_POINTER;
  *out = NULL;
  if (!iid)
    return E_POINTER;
  if (rm_guid_eq(iid, &rm_iid_unknown) ||
      (o->kind != RM_KIND_D3DRM && rm_guid_eq(iid, &IID_IDirect3DRMObject)) ||
      (is_visual(o->kind) && rm_guid_eq(iid, &IID_IDirect3DRMVisual))) {
    *out = o->iface;
    o->refs++;
    return S_OK;
  }
  for (i = 0; rm_vtbls[i].vtbl; i++)
    if (rm_vtbls[i].kind == o->kind && rm_guid_eq(iid, rm_vtbls[i].iid)) {
      *out = (char *)o + rm_vtbls[i].offset;
      o->refs++;
      return S_OK;
    }
  return E_NOINTERFACE;
}

/* IUnknown::QueryInterface of all objects. */
HRESULT rm_obj_QueryInterface(rm_obj *o, REFIID iid, LPVOID FAR *out) {
  return rm_query(o, (const IID *)iid, out);
}

/* IUnknown::AddRef of all objects. */
ULONG rm_obj_AddRef(rm_obj *o) {
  return ++o->refs;
}

/* IUnknown::Release of all objects. On the last release it calls the destroy callbacks and frees the object. */
ULONG rm_obj_Release(rm_obj *o) {
  if (o->refs == 0)
    return 0;
  if (--o->refs > 0)
    return o->refs;
  /* The destroy callbacks see the object with one reference, so that a
   * callback can call its methods. */
  o->refs = 1;
  while (o->destroy_cbs) {
    rm_cb *c = o->destroy_cbs;
    o->destroy_cbs = c->next;
    ((D3DRMOBJECTCALLBACK)c->fn)((LPDIRECT3DRMOBJECT)o->iface, c->arg);
    free(c);
  }
  o->refs = 0;
  if (o->free)
    o->free(o);
  if (o->rm) {
    if (o->all_prev)
      o->all_prev->all_next = o->all_next;
    else
      o->rm->all = o->all_next;
    if (o->all_next)
      o->all_next->all_prev = o->all_prev;
    rm_unref(o->rm);
  }
  free(o->name);
  free(o);
  return 0;
}

/* IDirect3DRMObject::Clone: makes a copy of the object (clone.c) and
 * gives its interface IID. */
HRESULT rm_obj_Clone(rm_obj *o, LPUNKNOWN outer, REFIID iid, LPVOID FAR *out) {
  rm_obj *n;
  HRESULT r;
  if (!out)
    return D3DRMERR_BADVALUE;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  r = rm_clone(o, &n);
  if (r != D3DRM_OK)
    return r;
  r = rm_query(n, (const IID *)iid, out);
  rm_unref(n);
  return r;
}

/* IDirect3DRMObject::AddDestroyCallback. */
HRESULT rm_obj_AddDestroyCallback(rm_obj *o, D3DRMOBJECTCALLBACK cb, LPVOID arg) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  return rm_cb_add(&o->destroy_cbs, (void (*)(void))cb, arg, 0) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMObject::DeleteDestroyCallback. */
HRESULT rm_obj_DeleteDestroyCallback(rm_obj *o, D3DRMOBJECTCALLBACK cb, LPVOID arg) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  rm_cb_del(&o->destroy_cbs, (void (*)(void))cb, arg);
  return D3DRM_OK;
}

/* IDirect3DRMObject::SetAppData. */
HRESULT rm_obj_SetAppData(rm_obj *o, DWORD data) {
  o->appdata = data;
  return D3DRM_OK;
}

/* IDirect3DRMObject::GetAppData. */
DWORD rm_obj_GetAppData(rm_obj *o) {
  return o->appdata;
}

/* IDirect3DRMObject::SetName. */
HRESULT rm_obj_SetName(rm_obj *o, LPCSTR name) {
  char *n = NULL;
  if (name) {
    n = rm_strdup(name);
    if (!n)
      return D3DRMERR_BADALLOC;
  }
  free(o->name);
  o->name = n;
  return D3DRM_OK;
}

/* Copies a string for GetName and GetClassName. */
static HRESULT give_string(const char *s, LPDWORD size, LPSTR out) {
  DWORD n;
  if (!size)
    return D3DRMERR_BADVALUE;
  n = s ? (DWORD)strlen(s) + 1 : 0;
  if (!out) {
    *size = n;
    return D3DRM_OK;
  }
  if (*size < n)
    return D3DRMERR_BADVALUE;
  if (n)
    memcpy(out, s, n);
  else if (*size)
    out[0] = 0;
  *size = n;
  return D3DRM_OK;
}

/* IDirect3DRMObject::GetName. */
HRESULT rm_obj_GetName(rm_obj *o, LPDWORD size, LPSTR name) {
  return give_string(o->name, size, name);
}

/* IDirect3DRMObject::GetClassName. */
HRESULT rm_obj_GetClassName(rm_obj *o, LPDWORD size, LPSTR name) {
  return give_string(o->class_name, size, name);
}

/* ---- Arrays ---- */

/* Gives the array of an array interface pointer. */
#define ARR(p) ((rm_array *)(void *)(p))

/* QueryInterface of an array: IUnknown and the IID of its type. */
static HRESULT arr_query(rm_array *a, REFIID riid, LPVOID FAR *out, const IID *own) {
  const IID *iid = (const IID *)riid;
  if (!out)
    return E_POINTER;
  if (rm_guid_eq(iid, &rm_iid_unknown) || rm_guid_eq(iid, own) ||
      rm_guid_eq(iid, &IID_IDirect3DRMArray)) {
    a->refs++;
    *out = &a->iface;
    return S_OK;
  }
  *out = NULL;
  return E_NOINTERFACE;
}

/* Release of an array. */
static ULONG arr_release(rm_array *a) {
  int i;
  if (--a->refs > 0)
    return a->refs;
  for (i = 0; a->picks && i < a->items.n; i++)
    rm_list_clear(&a->picks[i].path, 1);
  free(a->picks);
  rm_list_clear(&a->items, 1);
  free(a);
  return 0;
}

/* GetElement of an array: the default interface of an element. */
static HRESULT arr_element(rm_array *a, DWORD i, void **out) {
  rm_obj *o;
  if (!out)
    return D3DRMERR_BADVALUE;
  if (i >= (DWORD)a->items.n) {
    *out = NULL;
    return D3DRMERR_BADVALUE;
  }
  o = a->items.v[i];
  o->refs++;
  /* The elements of an animation array are IDirect3DRMAnimation2. */
  *out = a->type == RM_ARR_ANIMATION ? (void *)&((rm_anim *)o)->if2 : o->iface;
  return D3DRM_OK;
}

/* Makes the methods and the vtable of one array interface. */
#define RM_ARRAY(I, ELEM)                                                                          \
  /* I::QueryInterface. */                                                                         \
  static HRESULT STDMETHODCALLTYPE arr_##I##_QueryInterface(I *This, REFIID riid, LPVOID FAR *out) {     \
    return arr_query(ARR(This), riid, out, &IID_##I);                                              \
  }                                                                                                \
  /* I::AddRef. */                                                                                 \
  static ULONG STDMETHODCALLTYPE arr_##I##_AddRef(I *This) {                                             \
    return ++ARR(This)->refs;                                                                      \
  }                                                                                                \
  /* I::Release. */                                                                                \
  static ULONG STDMETHODCALLTYPE arr_##I##_Release(I *This) {                                            \
    return arr_release(ARR(This));                                                                 \
  }                                                                                                \
  /* I::GetSize. */                                                                                \
  static DWORD STDMETHODCALLTYPE arr_##I##_GetSize(I *This) {                                            \
    return (DWORD)ARR(This)->items.n;                                                              \
  }                                                                                                \
  /* I::GetElement. */                                                                             \
  static HRESULT STDMETHODCALLTYPE arr_##I##_GetElement(I *This, DWORD i, ELEM FAR *out) {               \
    return arr_element(ARR(This), i, (void **)out);                                                \
  }                                                                                                \
  static const I##Vtbl I##_vtbl = {arr_##I##_QueryInterface, arr_##I##_AddRef, arr_##I##_Release, arr_##I##_GetSize,       \
                                   arr_##I##_GetElement};

/* The array interfaces: one RM_ARRAY for each array type. */
RM_ARRAY(IDirect3DRMDeviceArray, LPDIRECT3DRMDEVICE)
RM_ARRAY(IDirect3DRMViewportArray, LPDIRECT3DRMVIEWPORT)
RM_ARRAY(IDirect3DRMFrameArray, LPDIRECT3DRMFRAME)
RM_ARRAY(IDirect3DRMVisualArray, LPDIRECT3DRMVISUAL)
RM_ARRAY(IDirect3DRMLightArray, LPDIRECT3DRMLIGHT)
RM_ARRAY(IDirect3DRMFaceArray, LPDIRECT3DRMFACE)
RM_ARRAY(IDirect3DRMObjectArray, LPDIRECT3DRMOBJECT)
RM_ARRAY(IDirect3DRMAnimationArray, LPDIRECT3DRMANIMATION2)

/* GetPick of the picked arrays: the visual, the frames of its path and
 * the description of the pick. */
static HRESULT arr_pick(rm_array *a, DWORD i, LPDIRECT3DRMVISUAL FAR *visual,
                        LPDIRECT3DRMFRAMEARRAY FAR *frames, D3DRMPICKDESC2 *desc, int v2) {
  const rm_pick *p;
  if (i >= (DWORD)a->items.n)
    return D3DRMERR_BADVALUE;
  p = &a->picks[i];
  if (frames) {
    rm_array *f = rm_array_new(RM_ARR_FRAME, &p->path);
    if (!f)
      return D3DRMERR_BADALLOC;
    *frames = (LPDIRECT3DRMFRAMEARRAY)(void *)&f->iface;
  }
  if (visual) {
    rm_obj *o = a->items.v[i];
    o->refs++;
    *visual = (LPDIRECT3DRMVISUAL)o->iface;
  }
  if (desc) {
    if (v2) {
      *desc = p->desc;
    } else {
      D3DRMPICKDESC *d = (D3DRMPICKDESC *)(void *)desc;
      d->ulFaceIdx = p->desc.ulFaceIdx;
      d->lGroupIdx = p->desc.lGroupIdx;
      d->vPosition = p->desc.dvPosition;
    }
  }
  return D3DRM_OK;
}

/* Makes the methods and the vtable of one picked array interface. */
#define RM_PICKED(I, DESC, V2)                                                                     \
  /* I::QueryInterface. */                                                                         \
  static HRESULT STDMETHODCALLTYPE arr_##I##_QueryInterface(I *This, REFIID riid,                  \
                                                            LPVOID FAR *out) {                     \
    return arr_query(ARR(This), riid, out, &IID_##I);                                              \
  }                                                                                                \
  /* I::AddRef. */                                                                                 \
  static ULONG STDMETHODCALLTYPE arr_##I##_AddRef(I *This) {                                       \
    return ++ARR(This)->refs;                                                                      \
  }                                                                                                \
  /* I::Release. */                                                                                \
  static ULONG STDMETHODCALLTYPE arr_##I##_Release(I *This) {                                      \
    return arr_release(ARR(This));                                                                 \
  }                                                                                                \
  /* I::GetSize. */                                                                                \
  static DWORD STDMETHODCALLTYPE arr_##I##_GetSize(I *This) {                                      \
    return (DWORD)ARR(This)->items.n;                                                              \
  }                                                                                                \
  /* I::GetPick. */                                                                                \
  static HRESULT STDMETHODCALLTYPE arr_##I##_GetPick(I *This, DWORD i,                             \
                                                     LPDIRECT3DRMVISUAL FAR *visual,               \
                                                     LPDIRECT3DRMFRAMEARRAY FAR *frames,           \
                                                     DESC *desc) {                                 \
    return arr_pick(ARR(This), i, visual, frames, (D3DRMPICKDESC2 *)(void *)desc, V2);             \
  }                                                                                                \
  static const I##Vtbl I##_vtbl = {arr_##I##_QueryInterface, arr_##I##_AddRef,                    \
                                   arr_##I##_Release, arr_##I##_GetSize, arr_##I##_GetPick};

/* The two picked array interfaces. */
RM_PICKED(IDirect3DRMPickedArray, D3DRMPICKDESC, 0)
RM_PICKED(IDirect3DRMPicked2Array, D3DRMPICKDESC2, 1)

/* The vtables of the array types, in the order of RM_ARR_*. */
static const void *const arr_vtbls[] = {
    &IDirect3DRMDeviceArray_vtbl, &IDirect3DRMViewportArray_vtbl, &IDirect3DRMFrameArray_vtbl,
    &IDirect3DRMVisualArray_vtbl, &IDirect3DRMLightArray_vtbl,    &IDirect3DRMFaceArray_vtbl,
    &IDirect3DRMObjectArray_vtbl, &IDirect3DRMAnimationArray_vtbl,
    &IDirect3DRMPickedArray_vtbl, &IDirect3DRMPicked2Array_vtbl};

/* Makes an array object of TYPE that holds a reference to each item of ITEMS. */
rm_array *rm_array_new(int type, const rm_list *items) {
  rm_array *a = (rm_array *)calloc(1, sizeof(*a));
  int i;
  if (!a)
    return NULL;
  a->iface.lpVtbl = arr_vtbls[type];
  a->refs = 1;
  a->type = type;
  for (i = 0; items && i < items->n; i++)
    if (rm_list_add(&a->items, items->v[i], 1)) {
      arr_release(a);
      return NULL;
    }
  return a;
}
