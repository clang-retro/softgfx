/* res8.c - the resource, surface, volume and swap chain interfaces of
 * Direct3D 8.
 *
 * The objects are the core objects (d3dcore.h). All the resources share
 * the methods of IDirect3DResource8, and all the textures share the
 * methods of IDirect3DBaseTexture8. The shared methods are functions of
 * the core object; the macros below make the typed functions of each
 * vtable from them.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "d3d8_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives 1 when riid is the IID iid. */
static int is_iid(REFIID riid, const GUID *iid) {
  return memcmp(riid, iid, sizeof(GUID)) == 0;
}

/* Gives the device interface of a core device with a new reference. */
static IDirect3DDevice8 *dev_iface(d3dc_device *d) {
  IDirect3DDevice8 *p = (IDirect3DDevice8 *)d3dc_device_iface(d);
  IDirect3DDevice8_AddRef(p);
  return p;
}

/* ---- The shared methods of the resources ---- */

/* Gives the resource for IUnknown, IDirect3DResource8, the base texture
 * interface (textures) and the interface of its kind. */
static HRESULT res_qi(d3dc_res *r, REFIID riid, void **ppv) {
  static const GUID *const own[] = {NULL,
                                    NULL,
                                    NULL,
                                    &IID_IDirect3DTexture8,
                                    &IID_IDirect3DVolumeTexture8,
                                    &IID_IDirect3DCubeTexture8,
                                    &IID_IDirect3DVertexBuffer8,
                                    &IID_IDirect3DIndexBuffer8};
  int tex = r->kind >= D3DC_TEXTURE && r->kind <= D3DC_CUBETEXTURE;
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, &IID_IDirect3DResource8) ||
      (tex && is_iid(riid, &IID_IDirect3DBaseTexture8)) || is_iid(riid, own[r->kind])) {
    d3dc_res_addref(r);
    *ppv = r;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Gives the device of the resource. */
static HRESULT res_device(d3dc_res *r, IDirect3DDevice8 **out) {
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

/* Fills the description of a level of a 2D texture or of a cube. */
static HRESULT level_desc(d3dc_res *t, UINT level, D3DSURFACE_DESC *d);

/* Makes the methods of IUnknown and IDirect3DResource8 for the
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
  static HRESULT STDMETHODCALLTYPE P##_GetDevice(I *This, IDirect3DDevice8 **out) {               \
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

/* Makes the methods of IDirect3DBaseTexture8 for the interface I. */
#define TEX_METHODS(P, I)                                                                         \
  RES_METHODS(P, I)                                                                               \
  static DWORD STDMETHODCALLTYPE P##_SetLOD(I *This, DWORD lod) {                                 \
    return tex_set_lod((d3dc_res *)This, lod);                                                    \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_GetLOD(I *This) {                                            \
    return ((d3dc_res *)This)->lod;                                                               \
  }                                                                                               \
  static DWORD STDMETHODCALLTYPE P##_GetLevelCount(I *This) {                                     \
    return ((d3dc_res *)This)->levels;                                                            \
  }

/* The first entries of the vtables of the resources and the textures. */
#define RES_VTBL(P)                                                                               \
  P##_QueryInterface, P##_AddRef, P##_Release, P##_GetDevice, P##_SetPrivateData,                 \
      P##_GetPrivateData, P##_FreePrivateData, P##_SetPriority, P##_GetPriority, P##_PreLoad,     \
      P##_GetType
#define TEX_VTBL(P) RES_VTBL(P), P##_SetLOD, P##_GetLOD, P##_GetLevelCount

/* Gives the surface of a level as an interface with a reference. */
static HRESULT give_level(d3dc_res *t, UINT face, UINT level, void **out) {
  d3dc_surf *s;
  if (!out)
    return D3DERR_INVALIDCALL;
  s = d3dc_tex_level(t, face, level);
  *out = s;
  if (!s)
    return D3DERR_INVALIDCALL;
  d3dc_surf_addref(s);
  return D3D_OK;
}

/* Locks a rectangle of a level of a 2D texture or of a cube. */
static HRESULT lock_level(d3dc_res *t, UINT face, UINT level, D3DLOCKED_RECT *lr,
                          const RECT *r, DWORD flags) {
  d3dc_surf *s = d3dc_tex_level(t, face, level);
  if (!s || !lr)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock(s, r, NULL, flags, &lr->pBits, &lr->Pitch, NULL);
}

/* Unlocks a level of a texture. */
static HRESULT unlock_level(d3dc_res *t, UINT face, UINT level) {
  d3dc_surf *s = d3dc_tex_level(t, face, level);
  return s ? d3dc_surf_unlock(s) : D3DERR_INVALIDCALL;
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

/* ---- IDirect3DTexture8 ---- */

TEX_METHODS(tex8, IDirect3DTexture8)

static HRESULT STDMETHODCALLTYPE tex8_GetLevelDesc(IDirect3DTexture8 *This, UINT level,
                                                  D3DSURFACE_DESC *d) {
  return level_desc((d3dc_res *)This, level, d);
}

static HRESULT STDMETHODCALLTYPE tex8_GetSurfaceLevel(IDirect3DTexture8 *This, UINT level,
                                                     IDirect3DSurface8 **out) {
  return give_level((d3dc_res *)This, 0, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE tex8_LockRect(IDirect3DTexture8 *This, UINT level,
                                              D3DLOCKED_RECT *lr, CONST RECT *r, DWORD flags) {
  return lock_level((d3dc_res *)This, 0, level, lr, r, flags);
}

static HRESULT STDMETHODCALLTYPE tex8_UnlockRect(IDirect3DTexture8 *This, UINT level) {
  return unlock_level((d3dc_res *)This, 0, level);
}

static HRESULT STDMETHODCALLTYPE tex8_AddDirtyRect(IDirect3DTexture8 *This, CONST RECT *r) {
  (void)r;
  d3dc_tex_dirty((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DTexture8Vtbl tex8_vtbl = {
    TEX_VTBL(tex8), tex8_GetLevelDesc, tex8_GetSurfaceLevel, tex8_LockRect, tex8_UnlockRect,
    tex8_AddDirtyRect};

/* ---- IDirect3DCubeTexture8 ---- */

TEX_METHODS(cube8, IDirect3DCubeTexture8)

static HRESULT STDMETHODCALLTYPE cube8_GetLevelDesc(IDirect3DCubeTexture8 *This, UINT level,
                                                   D3DSURFACE_DESC *d) {
  return level_desc((d3dc_res *)This, level, d);
}

static HRESULT STDMETHODCALLTYPE cube8_GetCubeMapSurface(IDirect3DCubeTexture8 *This,
                                                        D3DCUBEMAP_FACES face, UINT level,
                                                        IDirect3DSurface8 **out) {
  return give_level((d3dc_res *)This, (UINT)face, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE cube8_LockRect(IDirect3DCubeTexture8 *This,
                                               D3DCUBEMAP_FACES face, UINT level,
                                               D3DLOCKED_RECT *lr, CONST RECT *r, DWORD flags) {
  return lock_level((d3dc_res *)This, (UINT)face, level, lr, r, flags);
}

static HRESULT STDMETHODCALLTYPE cube8_UnlockRect(IDirect3DCubeTexture8 *This,
                                                 D3DCUBEMAP_FACES face, UINT level) {
  return unlock_level((d3dc_res *)This, (UINT)face, level);
}

static HRESULT STDMETHODCALLTYPE cube8_AddDirtyRect(IDirect3DCubeTexture8 *This,
                                                   D3DCUBEMAP_FACES face, CONST RECT *r) {
  (void)face;
  (void)r;
  d3dc_tex_dirty((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DCubeTexture8Vtbl cube8_vtbl = {
    TEX_VTBL(cube8), cube8_GetLevelDesc, cube8_GetCubeMapSurface, cube8_LockRect,
    cube8_UnlockRect, cube8_AddDirtyRect};

/* ---- IDirect3DVolumeTexture8 ---- */

TEX_METHODS(vtex8, IDirect3DVolumeTexture8)

/* Fills the description of a volume. */
static HRESULT volume_desc(const d3dc_surf *s, D3DVOLUME_DESC *d) {
  if (!s || !d)
    return D3DERR_INVALIDCALL;
  d->Format = (D3DFORMAT)s->format;
  d->Type = D3DRTYPE_VOLUME;
  d->Usage = s->usage;
  d->Pool = (D3DPOOL)s->pool;
  d->Size = d3dc_surf_size(s);
  d->Width = s->width;
  d->Height = s->height;
  d->Depth = s->depth;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE vtex8_GetLevelDesc(IDirect3DVolumeTexture8 *This, UINT level,
                                                   D3DVOLUME_DESC *d) {
  return volume_desc(d3dc_tex_level((d3dc_res *)This, 0, level), d);
}

static HRESULT STDMETHODCALLTYPE vtex8_GetVolumeLevel(IDirect3DVolumeTexture8 *This, UINT level,
                                                     IDirect3DVolume8 **out) {
  return give_level((d3dc_res *)This, 0, level, (void **)out);
}

static HRESULT STDMETHODCALLTYPE vtex8_LockBox(IDirect3DVolumeTexture8 *This, UINT level,
                                              D3DLOCKED_BOX *lb, CONST D3DBOX *b, DWORD flags) {
  UINT box[6];
  d3dc_surf *s = d3dc_tex_level((d3dc_res *)This, 0, level);
  if (!s || !lb)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock(s, NULL, core_box(b, box), flags, &lb->pBits, &lb->RowPitch,
                        &lb->SlicePitch);
}

static HRESULT STDMETHODCALLTYPE vtex8_UnlockBox(IDirect3DVolumeTexture8 *This, UINT level) {
  return unlock_level((d3dc_res *)This, 0, level);
}

static HRESULT STDMETHODCALLTYPE vtex8_AddDirtyBox(IDirect3DVolumeTexture8 *This,
                                                  CONST D3DBOX *b) {
  (void)b;
  d3dc_tex_dirty((d3dc_res *)This);
  return D3D_OK;
}

static const IDirect3DVolumeTexture8Vtbl vtex8_vtbl = {
    TEX_VTBL(vtex8), vtex8_GetLevelDesc, vtex8_GetVolumeLevel, vtex8_LockBox, vtex8_UnlockBox,
    vtex8_AddDirtyBox};

/* ---- IDirect3DVertexBuffer8 and IDirect3DIndexBuffer8 ---- */

/* Locks size bytes (0: to the end) of a buffer from off. */
static HRESULT buf_lock(d3dc_res *b, UINT off, UINT size, BYTE **data) {
  if (!data)
    return D3DERR_INVALIDCALL;
  return d3dc_buf_lock(b, off, size, (void **)data);
}

/* Makes the methods that the two buffer interfaces share. */
#define BUF_METHODS(P, I)                                                                         \
  RES_METHODS(P, I)                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_Lock(I *This, UINT off, UINT size, BYTE **data,            \
                                            DWORD flags) {                                        \
    (void)flags;                                                                                  \
    return buf_lock((d3dc_res *)This, off, size, data);                                           \
  }                                                                                               \
  static HRESULT STDMETHODCALLTYPE P##_Unlock(I *This) {                                          \
    return d3dc_buf_unlock((d3dc_res *)This);                                                     \
  }

BUF_METHODS(vb8, IDirect3DVertexBuffer8)
BUF_METHODS(ib8, IDirect3DIndexBuffer8)

static HRESULT STDMETHODCALLTYPE vb8_GetDesc(IDirect3DVertexBuffer8 *This,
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

static HRESULT STDMETHODCALLTYPE ib8_GetDesc(IDirect3DIndexBuffer8 *This,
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

static const IDirect3DVertexBuffer8Vtbl vb8_vtbl = {RES_VTBL(vb8), vb8_Lock, vb8_Unlock,
                                                    vb8_GetDesc};
static const IDirect3DIndexBuffer8Vtbl ib8_vtbl = {RES_VTBL(ib8), ib8_Lock, ib8_Unlock,
                                                   ib8_GetDesc};

/* ---- IDirect3DSurface8 and IDirect3DVolume8 ---- */

/* Gives the surface for IUnknown and the interface of its kind. */
static HRESULT surf_qi(d3dc_surf *s, REFIID riid, void **ppv) {
  const GUID *own = s->kind == D3DC_VOLUME ? &IID_IDirect3DVolume8 : &IID_IDirect3DSurface8;
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, own)) {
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
  return IDirect3DDevice8_QueryInterface((IDirect3DDevice8 *)d3dc_device_iface(s->dev), riid,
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
  static HRESULT STDMETHODCALLTYPE P##_GetDevice(I *This, IDirect3DDevice8 **out) {               \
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

SURF_METHODS(surf8, IDirect3DSurface8)
SURF_METHODS(vol8, IDirect3DVolume8)

/* Fills the description of a 2D surface. */
static HRESULT surface_desc(const d3dc_surf *s, D3DSURFACE_DESC *d) {
  if (!s || !d)
    return D3DERR_INVALIDCALL;
  d->Format = (D3DFORMAT)s->format;
  d->Type = D3DRTYPE_SURFACE;
  d->Usage = s->usage;
  d->Pool = (D3DPOOL)s->pool;
  d->Size = d3dc_surf_size(s);
  d->MultiSampleType = D3DMULTISAMPLE_NONE;
  d->Width = s->width;
  d->Height = s->height;
  return D3D_OK;
}

static HRESULT level_desc(d3dc_res *t, UINT level, D3DSURFACE_DESC *d) {
  return surface_desc(d3dc_tex_level(t, 0, level), d);
}

static HRESULT STDMETHODCALLTYPE surf8_GetDesc(IDirect3DSurface8 *This, D3DSURFACE_DESC *d) {
  return surface_desc((d3dc_surf *)This, d);
}

static HRESULT STDMETHODCALLTYPE surf8_LockRect(IDirect3DSurface8 *This, D3DLOCKED_RECT *lr,
                                               CONST RECT *r, DWORD flags) {
  if (!lr)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock((d3dc_surf *)This, r, NULL, flags, &lr->pBits, &lr->Pitch, NULL);
}

static HRESULT STDMETHODCALLTYPE surf8_UnlockRect(IDirect3DSurface8 *This) {
  return d3dc_surf_unlock((d3dc_surf *)This);
}

static HRESULT STDMETHODCALLTYPE vol8_GetDesc(IDirect3DVolume8 *This, D3DVOLUME_DESC *d) {
  return volume_desc((d3dc_surf *)This, d);
}

static HRESULT STDMETHODCALLTYPE vol8_LockBox(IDirect3DVolume8 *This, D3DLOCKED_BOX *lb,
                                             CONST D3DBOX *b, DWORD flags) {
  UINT box[6];
  if (!lb)
    return D3DERR_INVALIDCALL;
  return d3dc_surf_lock((d3dc_surf *)This, NULL, core_box(b, box), flags, &lb->pBits,
                        &lb->RowPitch, &lb->SlicePitch);
}

static HRESULT STDMETHODCALLTYPE vol8_UnlockBox(IDirect3DVolume8 *This) {
  return d3dc_surf_unlock((d3dc_surf *)This);
}

static const IDirect3DSurface8Vtbl surf8_vtbl = {
    surf8_QueryInterface,   surf8_AddRef,       surf8_Release,
    surf8_GetDevice,        surf8_SetPrivateData, surf8_GetPrivateData,
    surf8_FreePrivateData,  surf8_GetContainer, surf8_GetDesc,
    surf8_LockRect,         surf8_UnlockRect};

static const IDirect3DVolume8Vtbl vol8_vtbl = {
    vol8_QueryInterface,  vol8_AddRef,         vol8_Release,       vol8_GetDevice,
    vol8_SetPrivateData,  vol8_GetPrivateData, vol8_FreePrivateData, vol8_GetContainer,
    vol8_GetDesc,         vol8_LockBox,        vol8_UnlockBox};

/* ---- IDirect3DSwapChain8 ---- */

static HRESULT STDMETHODCALLTYPE swap8_QueryInterface(IDirect3DSwapChain8 *This, REFIID riid,
                                                     void **ppv) {
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, &IID_IDirect3DSwapChain8)) {
    d3dc_swap_addref((d3dc_swap *)This);
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE swap8_AddRef(IDirect3DSwapChain8 *This) {
  return d3dc_swap_addref((d3dc_swap *)This);
}

static ULONG STDMETHODCALLTYPE swap8_Release(IDirect3DSwapChain8 *This) {
  return d3dc_swap_release((d3dc_swap *)This);
}

static HRESULT STDMETHODCALLTYPE swap8_Present(IDirect3DSwapChain8 *This, CONST RECT *src,
                                              CONST RECT *dst, HWND hwnd,
                                              CONST RGNDATA *dirty) {
  (void)dirty;
  return d3dc_swap_present((d3dc_swap *)This, src, dst, hwnd);
}

/* Gives the back buffer of a swap chain. softgfx keeps one back buffer,
 * so each index gives it. */
HRESULT d3d8_back_buffer(d3dc_swap *s, UINT i, D3DBACKBUFFER_TYPE type,
                         IDirect3DSurface8 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (i >= s->pp.count || type != D3DBACKBUFFER_TYPE_MONO || !s->back)
    return D3DERR_INVALIDCALL;
  d3dc_surf_addref(s->back);
  *out = (IDirect3DSurface8 *)s->back;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE swap8_GetBackBuffer(IDirect3DSwapChain8 *This, UINT i,
                                                    D3DBACKBUFFER_TYPE type,
                                                    IDirect3DSurface8 **out) {
  return d3d8_back_buffer((d3dc_swap *)This, i, type, out);
}

static const IDirect3DSwapChain8Vtbl swap8_vtbl = {swap8_QueryInterface, swap8_AddRef,
                                                   swap8_Release, swap8_Present,
                                                   swap8_GetBackBuffer};

/* ---- The tables of the core ---- */

const d3dc_vtbls d3d8_vtbls = {&surf8_vtbl, &vol8_vtbl, &tex8_vtbl, &cube8_vtbl,
                               &vtex8_vtbl, &vb8_vtbl,  &ib8_vtbl,  &swap8_vtbl};

/* Gives the core resource of an interface pointer of softgfx. */
d3dc_res *d3d8_res(const void *p) {
  const void *vt = p ? *(const void *const *)p : NULL;
  if (vt == &tex8_vtbl || vt == &cube8_vtbl || vt == &vtex8_vtbl || vt == &vb8_vtbl ||
      vt == &ib8_vtbl)
    return (d3dc_res *)p;
  return NULL;
}

/* Gives the core surface of an interface pointer of softgfx. */
d3dc_surf *d3d8_surf(const void *p) {
  const void *vt = p ? *(const void *const *)p : NULL;
  if (vt == &surf8_vtbl || vt == &vol8_vtbl)
    return (d3dc_surf *)p;
  return NULL;
}
