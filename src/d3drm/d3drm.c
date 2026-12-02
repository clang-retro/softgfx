/* d3drm.c - the Direct3DRM object: it makes the other objects.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases the contents of the Direct3DRM object. */
static void d3drm_free(rm_obj *o) {
  rm_d3drm *rm = (rm_d3drm *)o;
  rm_list_clear(&rm->devices, 0);
  free(rm->search);
}

/* Makes a Direct3DRM object and gives its IDirect3DRM interface. */
HRESULT WINAPI Direct3DRMCreate(LPDIRECT3DRM FAR *d3drm) {
  rm_d3drm *rm;
  if (!d3drm)
    return D3DRMERR_BADVALUE;
  rm = (rm_d3drm *)rm_obj_new(NULL, RM_KIND_D3DRM, sizeof(rm_d3drm), offsetof(rm_d3drm, if1),
                              "Direct3DRM", d3drm_free);
  *d3drm = NULL;
  if (!rm)
    return D3DRMERR_BADALLOC;
  rm->tex_colors = 256;
  rm->tex_shades = 16;
  rm->options = D3DRMOPTIONS_RIGHTHANDED;
  *d3drm = &rm->if1;
  return D3DRM_OK;
}

/* Gives the result of a maker: the new object, or D3DRMERR_BADALLOC. */
static HRESULT made(void *o, void *out) {
  *(void **)out = o;
  return o ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRM::CreateObject: makes an object of a class, without its
 * initialization. */
HRESULT rm_d3drm_CreateObject(rm_d3drm *rm, REFCLSID clsid, LPUNKNOWN outer, REFIID iid,
                              LPVOID FAR *out) {
  const GUID *c = (const GUID *)clsid;
  rm_obj *o = NULL;
  HRESULT hr;
  if (!out)
    return D3DRMERR_BADVALUE;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (rm_guid_eq(c, &CLSID_CDirect3DRMFrame))
    o = (rm_obj *)rm_frame_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMMesh))
    o = (rm_obj *)rm_mesh_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMMeshBuilder))
    o = (rm_obj *)rm_mb_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMFace))
    o = (rm_obj *)rm_face_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMLight))
    o = (rm_obj *)rm_light_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMTexture))
    o = (rm_obj *)rm_tex_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMWrap))
    o = (rm_obj *)rm_wrap_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMMaterial))
    o = (rm_obj *)rm_mat_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMDevice))
    o = (rm_obj *)rm_dev_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMViewport))
    o = (rm_obj *)rm_vp_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMAnimation))
    o = (rm_obj *)rm_anim_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMAnimationSet))
    o = (rm_obj *)rm_aset_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMUserVisual))
    o = (rm_obj *)rm_uvis_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMShadow))
    o = (rm_obj *)rm_shadow_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMClippedVisual))
    o = (rm_obj *)rm_clip_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMProgressiveMesh))
    o = (rm_obj *)rm_pmesh_new(rm);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMViewportInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_VP);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMFrameInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_FRAME);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMMeshInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_MESH);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMLightInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_LIGHT);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMMaterialInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_MAT);
  else if (rm_guid_eq(c, &CLSID_CDirect3DRMTextureInterpolator))
    o = (rm_obj *)rm_ik_new(rm, RM_KIND_IK_TEX);
  else
    return CLASS_E_CLASSNOTAVAILABLE;
  if (!o)
    return D3DRMERR_BADALLOC;
  hr = rm_query(o, (const IID *)iid, out);
  rm_obj_Release(o);
  return hr;
}

/* IDirect3DRM::CreateFrame. */
HRESULT rm_d3drm_CreateFrame(rm_d3drm *rm, rm_frame *parent, rm_frame **out) {
  rm_frame *f = rm_frame_new(rm);
  if (!f)
    return D3DRMERR_BADALLOC;
  if (parent && rm_frame_AddChild(parent, f) != D3DRM_OK) {
    rm_unref(f);
    return D3DRMERR_BADALLOC;
  }
  *out = f;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateMesh. */
HRESULT rm_d3drm_CreateMesh(rm_d3drm *rm, rm_mesh **out) {
  return made(rm_mesh_new(rm), out);
}

/* IDirect3DRM::CreateMeshBuilder. */
HRESULT rm_d3drm_CreateMeshBuilder(rm_d3drm *rm, rm_mb **out) {
  return made(rm_mb_new(rm), out);
}

/* IDirect3DRM::CreateFace. */
HRESULT rm_d3drm_CreateFace(rm_d3drm *rm, rm_face **out) {
  return made(rm_face_new(rm), out);
}

/* IDirect3DRM::CreateTexture: a texture of an image of the program. */
HRESULT rm_d3drm_CreateTexture(rm_d3drm *rm, LPD3DRMIMAGE image, rm_tex **out) {
  rm_tex *t;
  HRESULT hr;
  if (!image)
    return D3DRMERR_BADVALUE;
  t = rm_tex_new(rm);
  if (!t)
    return D3DRMERR_BADALLOC;
  hr = rm_tex_InitFromImage(t, image);
  if (hr != D3DRM_OK) {
    rm_unref(t);
    return hr;
  }
  *out = t;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateTextureFromSurface. */
HRESULT rm_d3drm_CreateTextureFromSurface(rm_d3drm *rm, LPDIRECTDRAWSURFACE s, rm_tex **out) {
  rm_tex *t;
  HRESULT hr;
  if (!s)
    return D3DRMERR_BADVALUE;
  t = rm_tex_new(rm);
  if (!t)
    return D3DRMERR_BADALLOC;
  hr = rm_tex_InitFromSurface(t, s);
  if (hr != D3DRM_OK) {
    rm_unref(t);
    return hr;
  }
  *out = t;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateLight. */
HRESULT rm_d3drm_CreateLight(rm_d3drm *rm, D3DRMLIGHTTYPE type, D3DCOLOR color, rm_light **out) {
  return rm_d3drm_CreateLightRGB(rm, type, D3DRMColorGetRed(color), D3DRMColorGetGreen(color),
                                 D3DRMColorGetBlue(color), out);
}

/* IDirect3DRM::CreateLightRGB. */
HRESULT rm_d3drm_CreateLightRGB(rm_d3drm *rm, D3DRMLIGHTTYPE type, D3DVALUE r, D3DVALUE g,
                                D3DVALUE b, rm_light **out) {
  rm_light *l = rm_light_new(rm);
  if (!l)
    return D3DRMERR_BADALLOC;
  l->type = type;
  l->r = r;
  l->g = g;
  l->b = b;
  *out = l;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateMaterial: a material with a specular power. */
HRESULT rm_d3drm_CreateMaterial(rm_d3drm *rm, D3DVALUE power, rm_mat **out) {
  rm_mat *m = rm_mat_new(rm);
  if (!m)
    return D3DRMERR_BADALLOC;
  m->power = power;
  *out = m;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateDevice: a device without a surface. The original
 * library does not implement this method on Windows, and this library
 * does the same. Use CreateDeviceFromSurface, CreateDeviceFromD3D or
 * CreateDeviceFromClipper. */
HRESULT rm_d3drm_CreateDevice(rm_d3drm *rm, DWORD w, DWORD h, rm_dev **out) {
  (void)rm;
  (void)w;
  (void)h;
  (void)out;
  return E_NOTIMPL;
}

/* Initializes a new device with an initializer, and gives it. */
#define NEW_DEVICE(init)                                                                           \
  do {                                                                                             \
    rm_dev *d = rm_dev_new(rm);                                                                    \
    HRESULT hr;                                                                                    \
    if (!d)                                                                                        \
      return D3DRMERR_BADALLOC;                                                                    \
    hr = init;                                                                                     \
    if (hr != D3DRM_OK) {                                                                          \
      rm_unref(d);                                                                                 \
      return hr;                                                                                   \
    }                                                                                              \
    *out = d;                                                                                      \
    return D3DRM_OK;                                                                               \
  } while (0)

/* IDirect3DRM::CreateDeviceFromSurface. */
HRESULT rm_d3drm_CreateDeviceFromSurface(rm_d3drm *rm, LPGUID guid, LPDIRECTDRAW dd,
                                         LPDIRECTDRAWSURFACE s, rm_dev **out) {
  NEW_DEVICE(rm_dev_InitFromSurface(d, guid, dd, s));
}

/* IDirect3DRM::CreateDeviceFromD3D. */
HRESULT rm_d3drm_CreateDeviceFromD3D(rm_d3drm *rm, LPDIRECT3D d3d, LPDIRECT3DDEVICE dev,
                                     rm_dev **out) {
  NEW_DEVICE(rm_dev_InitFromD3D(d, d3d, dev));
}

/* IDirect3DRM2::CreateDeviceFromD3D. */
HRESULT rm_d3drm_CreateDeviceFromD3D2(rm_d3drm *rm, LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 dev,
                                      rm_dev **out) {
  NEW_DEVICE(rm_dev_InitFromD3D2(d, d3d, dev));
}

/* IDirect3DRM::CreateDeviceFromClipper. */
HRESULT rm_d3drm_CreateDeviceFromClipper(rm_d3drm *rm, LPDIRECTDRAWCLIPPER clip, LPGUID guid,
                                         int w, int h, rm_dev **out) {
  NEW_DEVICE(rm_dev_InitFromClipper(d, clip, guid, w, h));
}

/* IDirect3DRM::CreateViewport. */
HRESULT rm_d3drm_CreateViewport(rm_d3drm *rm, rm_dev *dev, rm_frame *camera, DWORD x, DWORD y,
                                DWORD w, DWORD h, rm_vp **out) {
  rm_vp *v;
  HRESULT hr;
  if (!dev || !camera)
    return D3DRMERR_BADOBJECT;
  v = rm_vp_new(rm);
  if (!v)
    return D3DRMERR_BADALLOC;
  hr = rm_vp_Init(v, dev, camera, x, y, w, h);
  if (hr != D3DRM_OK) {
    rm_unref(v);
    return hr;
  }
  *out = v;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateWrap. */
HRESULT rm_d3drm_CreateWrap(rm_d3drm *rm, D3DRMWRAPTYPE type, rm_frame *ref, D3DVALUE ox,
                            D3DVALUE oy, D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz,
                            D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov,
                            D3DVALUE su, D3DVALUE sv, rm_wrap **out) {
  rm_wrap *w = rm_wrap_new(rm);
  HRESULT hr;
  if (!w)
    return D3DRMERR_BADALLOC;
  hr = rm_wrap_Init(w, type, ref, ox, oy, oz, dx, dy, dz, ux, uy, uz, ou, ov, su, sv);
  if (hr != D3DRM_OK) {
    rm_unref(w);
    return hr;
  }
  *out = w;
  return D3DRM_OK;
}

/* IDirect3DRM::LoadTexture: a texture from a file (.bmp or .ppm). */
HRESULT rm_d3drm_LoadTexture(rm_d3drm *rm, const char FAR *name, rm_tex **out) {
  rm_tex *t;
  HRESULT hr;
  if (!name)
    return D3DRMERR_BADVALUE;
  t = rm_tex_new(rm);
  if (!t)
    return D3DRMERR_BADALLOC;
  hr = rm_tex_InitFromFile(t, name);
  if (hr != D3DRM_OK) {
    rm_unref(t);
    return hr;
  }
  *out = t;
  return D3DRM_OK;
}

/* IDirect3DRM::LoadTextureFromResource. */
HRESULT rm_d3drm_LoadTextureFromResource(rm_d3drm *rm, HRSRC res, rm_tex **out) {
  (void)rm;
  (void)res;
  (void)out;
  return D3DRMERR_FILENOTFOUND;
}

/* IDirect3DRM3::LoadTextureFromResource. */
HRESULT rm_d3drm_LoadTextureFromResource2(rm_d3drm *rm, HMODULE mod, LPCSTR name, LPCSTR type,
                                          rm_tex **out) {
  (void)rm;
  (void)mod;
  (void)name;
  (void)type;
  (void)out;
  return D3DRMERR_FILENOTFOUND;
}

/* IDirect3DRM::SetSearchPath. */
HRESULT rm_d3drm_SetSearchPath(rm_d3drm *rm, LPCSTR path) {
  char *p = rm_strdup(path ? path : "");
  if (!p)
    return D3DRMERR_BADALLOC;
  free(rm->search);
  rm->search = p;
  return D3DRM_OK;
}

/* IDirect3DRM::AddSearchPath: adds a path at the end, after a ';'. */
HRESULT rm_d3drm_AddSearchPath(rm_d3drm *rm, LPCSTR path) {
  size_t a, b;
  char *p;
  if (!path)
    return D3DRMERR_BADVALUE;
  if (!rm->search || !rm->search[0])
    return rm_d3drm_SetSearchPath(rm, path);
  a = strlen(rm->search);
  b = strlen(path);
  p = (char *)malloc(a + b + 2);
  if (!p)
    return D3DRMERR_BADALLOC;
  memcpy(p, rm->search, a);
  p[a] = ';';
  memcpy(p + a + 1, path, b + 1);
  free(rm->search);
  rm->search = p;
  return D3DRM_OK;
}

/* IDirect3DRM::GetSearchPath. */
HRESULT rm_d3drm_GetSearchPath(rm_d3drm *rm, DWORD FAR *size, LPSTR path) {
  const char *s = rm->search ? rm->search : "";
  DWORD n = (DWORD)strlen(s) + 1;
  if (!size)
    return D3DRMERR_BADVALUE;
  if (path) {
    if (*size < n)
      return D3DRMERR_BADVALUE;
    memcpy(path, s, n);
  }
  *size = n;
  return D3DRM_OK;
}

/* IDirect3DRM::SetDefaultTextureColors. */
HRESULT rm_d3drm_SetDefaultTextureColors(rm_d3drm *rm, DWORD n) {
  rm->tex_colors = n;
  return D3DRM_OK;
}

/* IDirect3DRM::SetDefaultTextureShades. */
HRESULT rm_d3drm_SetDefaultTextureShades(rm_d3drm *rm, DWORD n) {
  rm->tex_shades = n;
  return D3DRM_OK;
}

/* IDirect3DRM::GetDevices. */
HRESULT rm_d3drm_GetDevices(rm_d3drm *rm, rm_array **out) {
  return made(rm_array_new(RM_ARR_DEVICE, &rm->devices), out);
}

/* IDirect3DRM::GetNamedObject. */
HRESULT rm_d3drm_GetNamedObject(rm_d3drm *rm, const char FAR *name, rm_obj **out) {
  rm_obj *o;
  if (!name)
    return D3DRMERR_BADVALUE;
  for (o = rm->all; o; o = o->all_next)
    if (o->name && strcmp(o->name, name) == 0) {
      o->refs++;
      *out = o;
      return D3DRM_OK;
    }
  return D3DRMERR_NOTFOUND;
}

/* IDirect3DRM::EnumerateObjects: calls the callback for each object. */
HRESULT rm_d3drm_EnumerateObjects(rm_d3drm *rm, D3DRMOBJECTCALLBACK cb, LPVOID arg) {
  rm_obj *o, *next;
  if (!cb)
    return D3DRMERR_BADVALUE;
  for (o = rm->all; o; o = next) {
    /* The callback can release the object: keep it until the next. */
    o->refs++;
    cb((LPDIRECT3DRMOBJECT)o->iface, arg);
    next = o->all_next;
    rm_obj_Release(o);
  }
  return D3DRM_OK;
}

/* IDirect3DRM::Tick: moves all the frames, draws all the viewports and
 * updates all the devices. */
HRESULT rm_d3drm_Tick(rm_d3drm *rm, D3DVALUE delta) {
  rm_obj *o;
  int i, j;
  for (o = rm->all; o; o = o->all_next)
    if (o->kind == RM_KIND_FRAME && !((rm_frame *)o)->parent)
      rm_frame_Move((rm_frame *)o, delta);
  for (i = 0; i < rm->devices.n; i++) {
    rm_dev *d = (rm_dev *)rm->devices.v[i];
    for (j = 0; j < d->viewports.n; j++) {
      rm_vp *v = (rm_vp *)d->viewports.v[j];
      if (!v->camera)
        continue;
      rm_vp_Clear(v);
      rm_vp_Render(v, rm_frame_root(v->camera));
    }
    rm_dev_Update(d);
  }
  return D3DRM_OK;
}

/* IDirect3DRM3::SetOptions. */
HRESULT rm_d3drm_SetOptions(rm_d3drm *rm, DWORD opt) {
  if ((opt & D3DRMOPTIONS_LEFTHANDED) && (opt & D3DRMOPTIONS_RIGHTHANDED))
    return D3DRMERR_BADVALUE;
  rm->options = opt;
  return D3DRM_OK;
}

/* IDirect3DRM3::GetOptions. */
HRESULT rm_d3drm_GetOptions(rm_d3drm *rm, LPDWORD opt) {
  if (!opt)
    return D3DRMERR_BADVALUE;
  *opt = rm->options;
  return D3DRM_OK;
}

/* IDirect3DRM3::RegisterClient: the library has no clients. */
HRESULT rm_d3drm_RegisterClient(rm_d3drm *rm, REFGUID guid, LPDWORD id) {
  (void)rm;
  (void)guid;
  if (id)
    *id = 0;
  return E_NOTIMPL;
}

/* IDirect3DRM3::UnregisterClient. */
HRESULT rm_d3drm_UnregisterClient(rm_d3drm *rm, REFGUID guid) {
  (void)rm;
  (void)guid;
  return D3DRMERR_CLIENTNOTREGISTERED;
}
