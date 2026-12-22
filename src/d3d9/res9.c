/* res9.c - the resource, surface, volume and swap chain interfaces of
 * Direct3D 9 and 9Ex.
 *
 * The objects are the core objects (d3dcore.h). All the resources share
 * the methods of IDirect3DResource9 (a surface is a resource in Direct3D
 * 9), and all the textures share the methods of IDirect3DBaseTexture9.
 * The shared methods are functions of the core object; the macros below
 * make the typed functions of each vtable from them.
 *
 * A texture of D3DUSAGE_AUTOGENMIPMAP has all its levels in the core,
 * but the program sees level 0 only. softgfx makes the other levels
 * from level 0 with StretchRect after each change of level 0.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "d3d9_int.h"

D3D9_METHODS_BEGIN

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives 1 when riid is the IID iid. */
static int is_iid(REFIID riid, const GUID *iid) {
  return memcmp(riid, iid, sizeof(GUID)) == 0;
}

/* Gives the device interface of a core device with a new reference. */
static IDirect3DDevice9 *dev_iface(d3dc_device *d) {
  IDirect3DDevice9 *p = (IDirect3DDevice9 *)d3dc_device_iface(d);
  IDirect3DDevice9_AddRef(p);
  return p;
}

/* ---- The shared methods of the resources ---- */

/* Gives the resource for IUnknown, IDirect3DResource9, the base texture
 * interface (textures) and the interface of its kind. */
static HRESULT res_qi(d3dc_res *r, REFIID riid, void **ppv) {
  static const GUID *const own[] = {NULL,
                                    NULL,
                                    NULL,
                                    &IID_IDirect3DTexture9,
                                    &IID_IDirect3DVolumeTexture9,
                                    &IID_IDirect3DCubeTexture9,
                                    &IID_IDirect3DVertexBuffer9,
                                    &IID_IDirect3DIndexBuffer9};
  int tex = r->kind >= D3DC_TEXTURE && r->kind <= D3DC_CUBETEXTURE;
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, &IID_IDirect3DResource9) ||
      (tex && is_iid(riid, &IID_IDirect3DBaseTexture9)) || is_iid(riid, own[r->kind])) {
    d3dc_res_addref(r);
    *ppv = r;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Gives the device of the resource. */
static HRESULT res_device(d3dc_res *r, IDirect3DDevice9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = dev_iface(r->dev);
  return D3D_OK;
}

/* Changes the priority of a managed resource and gives the old one. */
static DWORD res_set_priority(d3dc_res *r, DWORD p) {
  DWORD old = r->priority;
  if (r->pool != D3DPOOL_MANAGED)
    return 0;
  r->priority = p;
  return old;
}

/* Changes the most detailed level of a managed texture and gives the
 * old one. */
static DWORD tex_set_lod(d3dc_res *t, DWORD lod) {
  DWORD old = t->lod;
  if (t->pool != D3DPOOL_MANAGED)
    return 0;
  t->lod = lod < t->levels ? lod : t->levels - 1;
  t->gl_valid = 0;
  return old;
}

/* Gives the number of levels that the program sees: 1 for an automatic
 * mipmap texture. */
static UINT levels9(const d3dc_res *t) {
  return t->autogen ? 1 : t->levels;
}

/* Makes the levels of an automatic mipmap texture from level 0. A
 * level is a reduced copy of the level before it. */
void d3d9_gen_mips(d3dc_res *t) {
  UINT f, l;
  int linear = t->autogen_filter != D3DTEXF_POINT;
  if (!t->autogen)
    return;
  for (f = 0; f < t->faces; f++)
    for (l = 1; l < t->levels; l++)
      d3dc_stretch_rect(d3dc_tex_level(t, f, l - 1), NULL, d3dc_tex_level(t, f, l), NULL, linear);
  d3dc_tex_dirty(t);
}

/* Changes the filter of the automatic mipmaps. */
static HRESULT tex_set_autogen(d3dc_res *t, D3DTEXTUREFILTERTYPE f) {
  if (f != D3DTEXF_POINT && f != D3DTEXF_LINEAR)
    return D3DERR_INVALIDCALL;
  t->autogen_filter = (DWORD)f;
  if (t->autogen)
    d3d9_gen_mips(t);
  return D3D_OK;
}

/* Fills the description of a level of a 2D texture or of a cube. */
static HRESULT level_desc(d3dc_res *t, UINT level, D3DSURFACE_DESC *d);

/* Makes the methods of IUnknown and IDirect3DResource9 for the
 * interface I (prefix P). */
#define RES_METHODS(P, I)                                                                         \
  static HRESULT STDMETHODCALLTYPE P##_QueryInterface(I *This, REFIID riid, void **ppv) {         \
    return res_qi((d3dc_res *)This, riid, ppv);                                                   \
  }                                                                                               \
  static ULONG STDMETHODCALLTYPE P##_AddRef(I *This) {                                            \
    return d3dc_res_addref((d3dc_res *)This);                                                     \
  }                                                                                               \
  static ULONG STDMETHODCALLTYPE P##_Release(I *This) {                                           \
    return d3dc_res_release((d3dc_res *)This);                                                    \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_GetDevice(I *This, IDirect3DDevice9 **out) {               \
    return res_device((d3dc_res *)This, out);                                                     \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_SetPrivateData(I *This, REFGUID g, CONST void *data,       \
                                                      DWORD size, DWORD flags) {                  \
    return d3dc_priv_set(&((d3dc_res *)This)->priv, g, data, size, flags);                        \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_GetPrivateData(I *This, REFGUID g, void *data,             \
                                                      DWORD *size) {                              \
    return d3dc_priv_get(&((d3dc_res *)This)->priv, g, data, size);                               \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_FreePrivateData(I *This, REFGUID g) {                      \
    return d3dc_priv_free(&((d3dc_res *)This)->priv, g);                                          \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_SetPriority(I *This, DWORD p) {                              \
    return res_set_priority((d3dc_res *)This, p);                                                 \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_GetPriority(I *This) {                                       \
    return ((d3dc_res *)This)->priority;                                                          \
  }                                                                                               \
  static void STDMETHODCALLTYPE P##_PreLoad(I *This) {                                            \
    (void)This;                                                                                   \
  }                                                                                               \
  static D3DRESOURCETYPE STDMETHODCALLTYPE P##_GetType(I *This) {                                 \
    return (D3DRESOURCETYPE)((d3dc_res *)This)->kind;                                             \
  }

/* Makes the methods of IDirect3DBaseTexture9 for the interface I. */
#define TEX_METHODS(P, I)                                                                         \
  RES_METHODS(P, I)                                                                               \
  static DWORD STDMETHODCALLTYPE P##_SetLOD(I *This, DWORD lod) {                                 \
    return tex_set_lod((d3dc_res *)This, lod);                                                    \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_GetLOD(I *This) {                                            \
    return ((d3dc_res *)This)->lod;                                                               \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_GetLevelCount(I *This) {                                     \
    return levels9((d3dc_res *)This);                                                             \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_SetAutoGenFilterType(I *This, D3DTEXTUREFILTERTYPE f) {    \
    return tex_set_autogen((d3dc_res *)This, f);                                                  \
  }                                                                                               \
  static D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE P##_GetAutoGenFilterType(I *This) {               \
    return (D3DTEXTUREFILTERTYPE)((d3dc_res *)This)->autogen_filter;                              \
  }                                                                                               \
  static void STDMETHODCALLTYPE P##_GenerateMipSubLevels(I *This) {                               \
    d3d9_gen_mips((d3dc_res *)This);                                                              \
  }

/* The first entries of the vtables of the resources and the textures. */
#define RES_VTBL(P)                                                                               \
  P##_QueryInterface, P##_AddRef, P##_Release, P##_GetDevice, P##_SetPrivateData,                 \
      P##_GetPrivateData, P##_FreePrivateData, P##_SetPriority, P##_GetPriority, P##_PreLoad,     \
      P##_GetType
#define TEX_VTBL(P)                                                                               \
  RES_VTBL(P), P##_SetLOD, P##_GetLOD, P##_GetLevelCount, P##_SetAutoGenFilterType,               \
      P##_GetAutoGenFilterType, P##_GenerateMipSubLevels

/* Gives the surface of a level as an interface with a reference. */
static HRESULT give_level(d3dc_res *t, UINT face, UINT level, void **out) {
  d3dc_surf *s;
  if (!out)
    return D3DERR_INVALIDCALL;
  s = level < levels9(t) ? d3dc_tex_level(t, face, level) : NULL;
  *out = s;
  if (!s)
    return D3DERR_INVALIDCALL;
  d3dc_surf_addref(s);
  return D3D_OK;
}

/* Locks a rectangle of a level of a 2D texture or of a cube. */
static HRESULT lock_level(d3dc_res *t, UINT face, UINT level, D3DLOCKED_RECT *lr,
                          const RECT *r, DWORD flags) {
  d3dc_surf *s = level < levels9(t) ? d3dc_tex_level(t, face, level) : NULL;
  if (!s || !lr)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock(s, r, NULL, flags, &lr->pBits, &lr->Pitch, NULL);
}

/* Unlocks a level of a texture. The levels of an automatic mipmap
 * texture follow level 0. */
static HRESULT unlock_level(d3dc_res *t, UINT face, UINT level) {
  d3dc_surf *s = level < levels9(t) ? d3dc_tex_level(t, face, level) : NULL;
  HRESULT hr = s ? d3dc_surf_unlock(s) : D3DERR_INVALIDCALL;
  if (SUCCEEDED(hr) && t->autogen)
    d3d9_gen_mips(t);
  return hr;
}

/* Tells that the texels of t changed. */
static void tex_changed(d3dc_res *t) {
  if (t->autogen)
    d3d9_gen_mips(t);
  else
    d3dc_tex_dirty(t);
}

/* Changes a D3DBOX (left, top, right, bottom, front, back) to the box of
 * the core (left, top, front, right, bottom, back). */
static const UINT *core_box(const D3DBOX *b, UINT *out) {
  if (!b)
    return NULL;
  out[0] = b->Left;
  out[1] = b->Top;
  out[2] = b->Front;
  out[3] = b->Right;
  out[4] = b->Bottom;
  out[5] = b->Back;
  return out;
}

/* ---- IDirect3DTexture9 ---- */

TEX_METHODS(tex9, IDirect3DTexture9)

static HRESULT STDMETHODCALLTYPE tex9_GetLevelDesc(IDirect3DTexture9 *This, UINT level,
                                                  D3DSURFACE_DESC *d) {
  return level_desc((d3dc_res *)This, level, d);
}

static HRESULT STDMETHODCALLTYPE tex9_GetSurfaceLevel(IDirect3DTexture9 *This, UINT level,
                                                     IDirect3DSurface9 **out) {
  return give_level((d3dc_res *)This, 0, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE tex9_LockRect(IDirect3DTexture9 *This, UINT level,
                                              D3DLOCKED_RECT *lr, CONST RECT *r, DWORD flags) {
  return lock_level((d3dc_res *)This, 0, level, lr, r, flags);
}

static HRESULT STDMETHODCALLTYPE tex9_UnlockRect(IDirect3DTexture9 *This, UINT level) {
  return unlock_level((d3dc_res *)This, 0, level);
}

static HRESULT STDMETHODCALLTYPE tex9_AddDirtyRect(IDirect3DTexture9 *This, CONST RECT *r) {
  (void)r;
  tex_changed((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DTexture9Vtbl tex9_vtbl = {
    TEX_VTBL(tex9), tex9_GetLevelDesc, tex9_GetSurfaceLevel, tex9_LockRect, tex9_UnlockRect,
    tex9_AddDirtyRect};

/* ---- IDirect3DCubeTexture9 ---- */

TEX_METHODS(cube9, IDirect3DCubeTexture9)

static HRESULT STDMETHODCALLTYPE cube9_GetLevelDesc(IDirect3DCubeTexture9 *This, UINT level,
                                                   D3DSURFACE_DESC *d) {
  return level_desc((d3dc_res *)This, level, d);
}

static HRESULT STDMETHODCALLTYPE cube9_GetCubeMapSurface(IDirect3DCubeTexture9 *This,
                                                        D3DCUBEMAP_FACES face, UINT level,
                                                        IDirect3DSurface9 **out) {
  return give_level((d3dc_res *)This, (UINT)face, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE cube9_LockRect(IDirect3DCubeTexture9 *This,
                                               D3DCUBEMAP_FACES face, UINT level,
                                               D3DLOCKED_RECT *lr, CONST RECT *r, DWORD flags) {
  return lock_level((d3dc_res *)This, (UINT)face, level, lr, r, flags);
}

static HRESULT STDMETHODCALLTYPE cube9_UnlockRect(IDirect3DCubeTexture9 *This,
                                                 D3DCUBEMAP_FACES face, UINT level) {
  return unlock_level((d3dc_res *)This, (UINT)face, level);
}

static HRESULT STDMETHODCALLTYPE cube9_AddDirtyRect(IDirect3DCubeTexture9 *This,
                                                   D3DCUBEMAP_FACES face, CONST RECT *r) {
  (void)face;
  (void)r;
  tex_changed((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DCubeTexture9Vtbl cube9_vtbl = {
    TEX_VTBL(cube9), cube9_GetLevelDesc, cube9_GetCubeMapSurface, cube9_LockRect,
    cube9_UnlockRect, cube9_AddDirtyRect};

/* ---- IDirect3DVolumeTexture9 ---- */

TEX_METHODS(vtex9, IDirect3DVolumeTexture9)

/* Fills the description of a volume. */
static HRESULT volume_desc(const d3dc_surf *s, D3DVOLUME_DESC *d) {
  if (!s || !d)
    return D3DERR_INVALIDCALL;
  d->Format = (D3DFORMAT)s->format;
  d->Type = D3DRTYPE_VOLUME;
  d->Usage = s->usage;
  d->Pool = (D3DPOOL)s->pool;
  d->Width = s->width;
  d->Height = s->height;
  d->Depth = s->depth;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE vtex9_GetLevelDesc(IDirect3DVolumeTexture9 *This, UINT level,
                                                   D3DVOLUME_DESC *d) {
  return volume_desc(d3dc_tex_level((d3dc_res *)This, 0, level), d);
}

static HRESULT STDMETHODCALLTYPE vtex9_GetVolumeLevel(IDirect3DVolumeTexture9 *This, UINT level,
                                                     IDirect3DVolume9 **out) {
  return give_level((d3dc_res *)This, 0, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE vtex9_LockBox(IDirect3DVolumeTexture9 *This, UINT level,
                                              D3DLOCKED_BOX *lb, CONST D3DBOX *b, DWORD flags) {
  UINT box[6];
  d3dc_surf *s = d3dc_tex_level((d3dc_res *)This, 0, level);
  if (!s || !lb)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock(s, NULL, core_box(b, box), flags, &lb->pBits, &lb->RowPitch,
                        &lb->SlicePitch);
}

static HRESULT STDMETHODCALLTYPE vtex9_UnlockBox(IDirect3DVolumeTexture9 *This, UINT level) {
  return unlock_level((d3dc_res *)This, 0, level);
}

static HRESULT STDMETHODCALLTYPE vtex9_AddDirtyBox(IDirect3DVolumeTexture9 *This,
                                                  CONST D3DBOX *b) {
  (void)b;
  d3dc_tex_dirty((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DVolumeTexture9Vtbl vtex9_vtbl = {
    TEX_VTBL(vtex9), vtex9_GetLevelDesc, vtex9_GetVolumeLevel, vtex9_LockBox, vtex9_UnlockBox,
    vtex9_AddDirtyBox};

/* ---- IDirect3DVertexBuffer9 and IDirect3DIndexBuffer9 ---- */

/* Locks size bytes (0: to the end) of a buffer from off. */
static HRESULT buf_lock(d3dc_res *b, UINT off, UINT size, void **data) {
  if (!data)
    return D3DERR_INVALIDCALL;
  return d3dc_buf_lock(b, off, size, data);
}

/* Makes the methods that the two buffer interfaces share. */
#define BUF_METHODS(P, I)                                                                         \
  RES_METHODS(P, I)                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_Lock(I *This, UINT off, UINT size, void **data,            \
                                            DWORD flags) {                                        \
    (void)flags;                                                                                  \
    return buf_lock((d3dc_res *)This, off, size, data);                                           \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_Unlock(I *This) {                                          \
    return d3dc_buf_unlock((d3dc_res *)This);                                                     \
  }

BUF_METHODS(vb9, IDirect3DVertexBuffer9)
BUF_METHODS(ib9, IDirect3DIndexBuffer9)

static HRESULT STDMETHODCALLTYPE vb9_GetDesc(IDirect3DVertexBuffer9 *This,
                                            D3DVERTEXBUFFER_DESC *d) {
  d3dc_res *b = (d3dc_res *)This;
  if (!d)
    return D3DERR_INVALIDCALL;
  d->Format = D3DFMT_VERTEXDATA;
  d->Type = D3DRTYPE_VERTEXBUFFER;
  d->Usage = b->usage;
  d->Pool = (D3DPOOL)b->pool;
  d->Size = b->size;
  d->FVF = b->fvf;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE ib9_GetDesc(IDirect3DIndexBuffer9 *This,
                                            D3DINDEXBUFFER_DESC *d) {
  d3dc_res *b = (d3dc_res *)This;
  if (!d)
    return D3DERR_INVALIDCALL;
  d->Format = (D3DFORMAT)b->format;
  d->Type = D3DRTYPE_INDEXBUFFER;
  d->Usage = b->usage;
  d->Pool = (D3DPOOL)b->pool;
  d->Size = b->size;
  return D3D_OK;
}

static const IDirect3DVertexBuffer9Vtbl vb9_vtbl = {RES_VTBL(vb9), vb9_Lock, vb9_Unlock,
                                                    vb9_GetDesc};
static const IDirect3DIndexBuffer9Vtbl ib9_vtbl = {RES_VTBL(ib9), ib9_Lock, ib9_Unlock,
                                                   ib9_GetDesc};

/* ---- IDirect3DSurface9 and IDirect3DVolume9 ---- */

/* Gives the surface for IUnknown and the interface of its kind. */
static HRESULT surf_qi(d3dc_surf *s, REFIID riid, void **ppv) {
  const GUID *own = s->kind == D3DC_VOLUME ? &IID_IDirect3DVolume9 : &IID_IDirect3DSurface9;
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, own) ||
      (s->kind != D3DC_VOLUME && is_iid(riid, &IID_IDirect3DResource9))) {
    d3dc_surf_addref(s);
    *ppv = s;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Gives the container of a surface: its texture, or the device. */
static HRESULT surf_container(d3dc_surf *s, REFIID riid, void **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  if (s->owner)
    return res_qi(s->owner, riid, out);
  return IDirect3DDevice9_QueryInterface((IDirect3DDevice9 *)d3dc_device_iface(s->dev), riid,
                                         out);
}

/* Makes the methods that the surface and the volume interfaces share. */
#define SURF_METHODS(P, I)                                                                        \
  static HRESULT STDMETHODCALLTYPE P##_QueryInterface(I *This, REFIID riid, void **ppv) {         \
    return surf_qi((d3dc_surf *)This, riid, ppv);                                                 \
  }                                                                                               \
  static ULONG STDMETHODCALLTYPE P##_AddRef(I *This) {                                            \
    return d3dc_surf_addref((d3dc_surf *)This);                                                   \
  }                                                                                               \
  static ULONG STDMETHODCALLTYPE P##_Release(I *This) {                                           \
    return d3dc_surf_release((d3dc_surf *)This);                                                  \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_GetDevice(I *This, IDirect3DDevice9 **out) {               \
    if (!out)                                                                                     \
      return D3DERR_INVALIDCALL;                                                                  \
    *out = dev_iface(((d3dc_surf *)This)->dev);                                                   \
    return D3D_OK;                                                                                \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_SetPrivateData(I *This, REFGUID g, CONST void *data,       \
                                                      DWORD size, DWORD flags) {                  \
    return d3dc_priv_set(&((d3dc_surf *)This)->priv, g, data, size, flags);                       \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_GetPrivateData(I *This, REFGUID g, void *data,             \
                                                      DWORD *size) {                              \
    return d3dc_priv_get(&((d3dc_surf *)This)->priv, g, data, size);                              \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_FreePrivateData(I *This, REFGUID g) {                      \
    return d3dc_priv_free(&((d3dc_surf *)This)->priv, g);                                         \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_GetContainer(I *This, REFIID riid, void **out) {           \
    return surf_container((d3dc_surf *)This, riid, out);                                          \
  }

SURF_METHODS(surf9, IDirect3DSurface9)
SURF_METHODS(vol9, IDirect3DVolume9)

/* The methods of IDirect3DResource9 of a surface. A surface has no
 * priority. */
static DWORD STDMETHODCALLTYPE surf9_SetPriority(IDirect3DSurface9 *This, DWORD p) {
  (void)This;
  (void)p;
  return 0;
}

static DWORD STDMETHODCALLTYPE surf9_GetPriority(IDirect3DSurface9 *This) {
  (void)This;
  return 0;
}

static void STDMETHODCALLTYPE surf9_PreLoad(IDirect3DSurface9 *This) {
  (void)This;
}

static D3DRESOURCETYPE STDMETHODCALLTYPE surf9_GetType(IDirect3DSurface9 *This) {
  (void)This;
  return D3DRTYPE_SURFACE;
}

/* softgfx has no GDI device contexts for its surfaces (as DirectDraw). */
static HRESULT STDMETHODCALLTYPE surf9_GetDC(IDirect3DSurface9 *This, HDC *hdc) {
  (void)This;
  if (hdc)
    *hdc = NULL;
  return D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE surf9_ReleaseDC(IDirect3DSurface9 *This, HDC hdc) {
  (void)This;
  (void)hdc;
  return D3DERR_INVALIDCALL;
}

/* Fills the description of a 2D surface. */
static HRESULT surface_desc(const d3dc_surf *s, D3DSURFACE_DESC *d) {
  if (!s || !d)
    return D3DERR_INVALIDCALL;
  d->Format = (D3DFORMAT)s->format;
  d->Type = D3DRTYPE_SURFACE;
  d->Usage = s->usage;
  d->Pool = (D3DPOOL)s->pool;
  d->MultiSampleType = D3DMULTISAMPLE_NONE;
  d->MultiSampleQuality = 0;
  d->Width = s->width;
  d->Height = s->height;
  return D3D_OK;
}

static HRESULT level_desc(d3dc_res *t, UINT level, D3DSURFACE_DESC *d) {
  return surface_desc(d3dc_tex_level(t, 0, level), d);
}

static HRESULT STDMETHODCALLTYPE surf9_GetDesc(IDirect3DSurface9 *This, D3DSURFACE_DESC *d) {
  return surface_desc((d3dc_surf *)This, d);
}

static HRESULT STDMETHODCALLTYPE surf9_LockRect(IDirect3DSurface9 *This, D3DLOCKED_RECT *lr,
                                               CONST RECT *r, DWORD flags) {
  if (!lr)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock((d3dc_surf *)This, r, NULL, flags, &lr->pBits, &lr->Pitch, NULL);
}

static HRESULT STDMETHODCALLTYPE surf9_UnlockRect(IDirect3DSurface9 *This) {
  return d3dc_surf_unlock((d3dc_surf *)This);
}

static HRESULT STDMETHODCALLTYPE vol9_GetDesc(IDirect3DVolume9 *This, D3DVOLUME_DESC *d) {
  return volume_desc((d3dc_surf *)This, d);
}

static HRESULT STDMETHODCALLTYPE vol9_LockBox(IDirect3DVolume9 *This, D3DLOCKED_BOX *lb,
                                             CONST D3DBOX *b, DWORD flags) {
  UINT box[6];
  if (!lb)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock((d3dc_surf *)This, NULL, core_box(b, box), flags, &lb->pBits,
                        &lb->RowPitch, &lb->SlicePitch);
}

static HRESULT STDMETHODCALLTYPE vol9_UnlockBox(IDirect3DVolume9 *This) {
  return d3dc_surf_unlock((d3dc_surf *)This);
}

static const IDirect3DSurface9Vtbl surf9_vtbl = {
    surf9_QueryInterface,  surf9_AddRef,          surf9_Release,       surf9_GetDevice,
    surf9_SetPrivateData,  surf9_GetPrivateData,  surf9_FreePrivateData, surf9_SetPriority,
    surf9_GetPriority,     surf9_PreLoad,         surf9_GetType,       surf9_GetContainer,
    surf9_GetDesc,         surf9_LockRect,        surf9_UnlockRect,    surf9_GetDC,
    surf9_ReleaseDC};

static const IDirect3DVolume9Vtbl vol9_vtbl = {
    vol9_QueryInterface,  vol9_AddRef,         vol9_Release,       vol9_GetDevice,
    vol9_SetPrivateData,  vol9_GetPrivateData, vol9_FreePrivateData, vol9_GetContainer,
    vol9_GetDesc,         vol9_LockBox,        vol9_UnlockBox};

/* ---- IDirect3DSwapChain9 and IDirect3DSwapChain9Ex ---- */

#define SWAP(p) ((d3dc_swap *)(void *)(p))

/* Gives 1 when the swap chain s belongs to a device of 9Ex. */
static int swap_ex(d3dc_swap *s) {
  return ((const d3d9_device *)d3dc_device_iface(s->dev))->ex;
}

static HRESULT STDMETHODCALLTYPE swap9_QueryInterface(IDirect3DSwapChain9Ex *This, REFIID riid,
                                                     void **ppv) {
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, &IID_IDirect3DSwapChain9) ||
      (swap_ex(SWAP(This)) && is_iid(riid, &IID_IDirect3DSwapChain9Ex))) {
    d3dc_swap_addref(SWAP(This));
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE swap9_AddRef(IDirect3DSwapChain9Ex *This) {
  return d3dc_swap_addref(SWAP(This));
}

static ULONG STDMETHODCALLTYPE swap9_Release(IDirect3DSwapChain9Ex *This) {
  return d3dc_swap_release(SWAP(This));
}

static HRESULT STDMETHODCALLTYPE swap9_Present(IDirect3DSwapChain9Ex *This, CONST RECT *src,
                                              CONST RECT *dst, HWND hwnd, CONST RGNDATA *dirty,
                                              DWORD flags) {
  HRESULT hr;
  (void)dirty;
  (void)flags;
  hr = d3dc_swap_present(SWAP(This), src, dst, hwnd);
  if (SUCCEEDED(hr))
    d3d9_count_present(SWAP(This)->dev);
  return hr;
}

static HRESULT STDMETHODCALLTYPE swap9_GetFrontBufferData(IDirect3DSwapChain9Ex *This,
                                                         IDirect3DSurface9 *dst) {
  d3dc_surf *s = d3d9_surf(dst);
  return s ? d3dc_front_buffer(SWAP(This)->dev, s) : D3DERR_INVALIDCALL;
}

/* Gives the back buffer of a swap chain. softgfx keeps one back buffer,
 * so each index gives it. */
HRESULT d3d9_back_buffer(d3dc_swap *s, UINT i, D3DBACKBUFFER_TYPE type,
                         IDirect3DSurface9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (i >= s->pp.count || type != D3DBACKBUFFER_TYPE_MONO || !s->back)
    return D3DERR_INVALIDCALL;
  d3dc_surf_addref(s->back);
  *out = (IDirect3DSurface9 *)s->back;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap9_GetBackBuffer(IDirect3DSwapChain9Ex *This, UINT i,
                                                    D3DBACKBUFFER_TYPE type,
                                                    IDirect3DSurface9 **out) {
  return d3d9_back_buffer(SWAP(This), i, type, out);
}

static HRESULT STDMETHODCALLTYPE swap9_GetRasterStatus(IDirect3DSwapChain9Ex *This,
                                                      D3DRASTER_STATUS *rs) {
  if (!rs)
    return D3DERR_INVALIDCALL;
  d3dc_raster_status(SWAP(This)->dev, &rs->InVBlank, &rs->ScanLine);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap9_GetDisplayMode(IDirect3DSwapChain9Ex *This,
                                                     D3DDISPLAYMODE *m) {
  uint32_t f;
  (void)This;
  if (!m)
    return D3DERR_INVALIDCALL;
  d3dc_display_mode(&m->Width, &m->Height, &m->RefreshRate, &f);
  m->Format = (D3DFORMAT)f;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap9_GetDevice(IDirect3DSwapChain9Ex *This,
                                                IDirect3DDevice9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = dev_iface(SWAP(This)->dev);
  return D3D_OK;
}

/* Writes the presentation parameters of a swap chain. */
void d3d9_give_params(const d3dc_swap *s, D3DPRESENT_PARAMETERS *pp) {
  pp->BackBufferWidth = s->pp.width;
  pp->BackBufferHeight = s->pp.height;
  pp->BackBufferFormat = (D3DFORMAT)s->pp.format;
  pp->BackBufferCount = s->pp.count;
}

static HRESULT STDMETHODCALLTYPE swap9_GetPresentParameters(IDirect3DSwapChain9Ex *This,
                                                           D3DPRESENT_PARAMETERS *pp) {
  const d3dc_present *p = &SWAP(This)->pp;
  if (!pp)
    return D3DERR_INVALIDCALL;
  memset(pp, 0, sizeof(*pp));
  d3d9_give_params(SWAP(This), pp);
  pp->MultiSampleType = D3DMULTISAMPLE_NONE;
  pp->SwapEffect = (D3DSWAPEFFECT)p->swap_effect;
  pp->hDeviceWindow = p->hwnd;
  pp->Windowed = p->windowed;
  pp->EnableAutoDepthStencil = p->auto_ds;
  pp->AutoDepthStencilFormat = (D3DFORMAT)p->ds_format;
  pp->Flags = p->flags;
  pp->PresentationInterval = p->interval;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap9_GetLastPresentCount(IDirect3DSwapChain9Ex *This,
                                                          UINT *count) {
  if (!count)
    return D3DERR_INVALIDCALL;
  *count = d3d9_present_count(SWAP(This)->dev);
  return D3D_OK;
}

/* softgfx has no statistics of the display: the counts are the present
 * count. */
static HRESULT STDMETHODCALLTYPE swap9_GetPresentStats(IDirect3DSwapChain9Ex *This,
                                                      D3DPRESENTSTATS *st) {
  if (!st)
    return D3DERR_INVALIDCALL;
  memset(st, 0, sizeof(*st));
  st->PresentCount = st->PresentRefreshCount = st->SyncRefreshCount =
      d3d9_present_count(SWAP(This)->dev);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap9_GetDisplayModeEx(IDirect3DSwapChain9Ex *This,
                                                       D3DDISPLAYMODEEX *m,
                                                       D3DDISPLAYROTATION *rot) {
  (void)This;
  if (m && m->Size < sizeof(*m))
    return D3DERR_INVALIDCALL;
  d3d9_mode_ex(m, rot);
  return D3D_OK;
}

static const IDirect3DSwapChain9ExVtbl swap9_vtbl = {
    swap9_QueryInterface,     swap9_AddRef,           swap9_Release,
    swap9_Present,            swap9_GetFrontBufferData, swap9_GetBackBuffer,
    swap9_GetRasterStatus,    swap9_GetDisplayMode,   swap9_GetDevice,
    swap9_GetPresentParameters, swap9_GetLastPresentCount, swap9_GetPresentStats,
    swap9_GetDisplayModeEx};

/* ---- The tables of the core ---- */

const d3dc_vtbls d3d9_vtbls = {&surf9_vtbl, &vol9_vtbl, &tex9_vtbl, &cube9_vtbl,
                               &vtex9_vtbl, &vb9_vtbl,  &ib9_vtbl,  &swap9_vtbl};

/* Gives the core resource of an interface pointer of softgfx. */
d3dc_res *d3d9_res(const void *p) {
  const void *vt = p ? *(const void *const *)p : NULL;
  if (vt == &tex9_vtbl || vt == &cube9_vtbl || vt == &vtex9_vtbl || vt == &vb9_vtbl ||
      vt == &ib9_vtbl)
    return (d3dc_res *)p;
  return NULL;
}

/* Gives the core surface of an interface pointer of softgfx. */
d3dc_surf *d3d9_surf(const void *p) {
  const void *vt = p ? *(const void *const *)p : NULL;
  if (vt == &surf9_vtbl || vt == &vol9_vtbl)
    return (d3dc_surf *)p;
  return NULL;
}

D3D9_METHODS_END
