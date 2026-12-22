/* dx7.c - the interfaces of DirectX 7 of softgfx: IDirect3D7 and
 * IDirect3DDevice7.
 *
 * A device of DirectX 7 keeps its viewport, its material and its
 * lights. The device draws with the code of the older devices. The
 * state blocks record render states, texture stage states, textures,
 * transforms, the viewport, the material, the lights and the clip
 * planes.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* Gives the object of a version 7 interface pointer. */
#define OBJ7(p) ((d3d_object *)(void *)((char *)(p)-offsetof(d3d_object, iface7)))
#define DEV7(p) ((d3d_device *)(void *)((char *)(p)-offsetof(d3d_device, iface7)))

/* ---- The device description ---- */

/* Fills the description of DirectX 7 of a device of the type guid. */
static void desc7(D3DDEVICEDESC7 *d, const GUID *guid) {
  D3DDEVICEDESC o;
  d3d_device_desc(&o, 1);
  memset(d, 0, sizeof(*d));
  d->dwDevCaps = o.dwDevCaps;
  if (d3d_guid_equal(guid, &IID_IDirect3DTnLHalDevice))
    d->dwDevCaps |= D3DDEVCAPS_HWTRANSFORMANDLIGHT;
  d->dpcLineCaps = o.dpcLineCaps;
  d->dpcTriCaps = o.dpcTriCaps;
  d->dwDeviceRenderBitDepth = o.dwDeviceRenderBitDepth;
  d->dwDeviceZBufferBitDepth = o.dwDeviceZBufferBitDepth;
  d->dwMinTextureWidth = o.dwMinTextureWidth;
  d->dwMinTextureHeight = o.dwMinTextureHeight;
  d->dwMaxTextureWidth = o.dwMaxTextureWidth;
  d->dwMaxTextureHeight = o.dwMaxTextureHeight;
  d->dwMaxTextureRepeat = o.dwMaxTextureRepeat;
  d->dwMaxTextureAspectRatio = o.dwMaxTextureAspectRatio;
  d->dwMaxAnisotropy = o.dwMaxAnisotropy;
  d->dwStencilCaps = o.dwStencilCaps;
  d->dwFVFCaps = o.dwFVFCaps;
  d->dwTextureOpCaps = o.dwTextureOpCaps;
  d->wMaxTextureBlendStages = o.wMaxTextureBlendStages;
  d->wMaxSimultaneousTextures = o.wMaxSimultaneousTextures;
  d->dwMaxActiveLights = D3D_MAX_LIGHTS;
  d->dvMaxVertexW = 1e10f;
  d->deviceGUID = *guid;
  d->wMaxUserClipPlanes = D3D_MAX_CLIP;
  d->wMaxVertexBlendMatrices = 4;
  d->dwVertexProcessingCaps = D3DVTXPCAPS_TEXGEN | D3DVTXPCAPS_MATERIALSOURCE7 |
                              D3DVTXPCAPS_VERTEXFOG | D3DVTXPCAPS_DIRECTIONALLIGHTS |
                              D3DVTXPCAPS_POSITIONALLIGHTS | D3DVTXPCAPS_LOCALVIEWER;
}

/* ---- IDirect3D7 ---- */

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE obj7_QueryInterface(IDirect3D7 FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_obj2_vtbl.QueryInterface(&OBJ7(This)->iface, riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE obj7_AddRef(IDirect3D7 FAR *This) {
  return d3d_obj2_vtbl.AddRef(&OBJ7(This)->iface);
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE obj7_Release(IDirect3D7 FAR *This) {
  return d3d_obj2_vtbl.Release(&OBJ7(This)->iface);
}

/* Calls cb for each device: the RGB device, the HAL device and the
 * T&L HAL device. They are the same device in softgfx. */
static HRESULT STDMETHODCALLTYPE obj7_EnumDevices(IDirect3D7 FAR *This,
                                                  LPD3DENUMDEVICESCALLBACK7 cb, LPVOID ctx) {
  static const struct {
    const GUID *guid;
    const char *desc, *name;
  } devs[3] = {
      {&IID_IDirect3DRGBDevice, "softgfx software rasterizer", "RGB Emulation"},
      {&IID_IDirect3DHALDevice, "softgfx HAL", "Direct3D HAL"},
      {&IID_IDirect3DTnLHalDevice, "softgfx T&L HAL", "Direct3D T&L HAL"},
  };
  int i;
  (void)This;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < 3; i++) {
    D3DDEVICEDESC7 d;
    char desc[64], name[64];
    desc7(&d, devs[i].guid);
    strcpy(desc, devs[i].desc);
    strcpy(name, devs[i].name);
    if (cb(desc, name, &d, ctx) == D3DENUMRET_CANCEL)
      break;
  }
  return D3D_OK;
}

/* Makes a device that draws to a surface. */
static HRESULT STDMETHODCALLTYPE obj7_CreateDevice(IDirect3D7 FAR *This, REFCLSID guid,
                                                   LPDIRECTDRAWSURFACE7 surf,
                                                   LPDIRECT3DDEVICE7 FAR *out) {
  dd_surface *s = DD_SURF(surf);
  LPDIRECT3DDEVICE2 d2;
  d3d_device *dev;
  HRESULT hr;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!s || !guid)
    return DDERR_INVALIDPARAMS;
  hr = d3d_device_create(OBJ7(This), (const GUID *)guid, s, &d2);
  if (FAILED(hr))
    return hr;
  dev = (d3d_device *)(void *)d2;
  dev->dx7 = 1;
  dev->guid7 = *(const GUID *)guid;
  dev->rs[D3DRENDERSTATE_SPECULARENABLE] = FALSE;
  d3d_device_use_stages(dev);
  *out = &dev->iface7;
  return D3D_OK;
}

/* Makes a vertex buffer and gives its IDirect3DVertexBuffer7
 * interface. */
static HRESULT STDMETHODCALLTYPE obj7_CreateVertexBuffer(IDirect3D7 FAR *This,
                                                         LPD3DVERTEXBUFFERDESC desc,
                                                         LPDIRECT3DVERTEXBUFFER7 FAR *out,
                                                         DWORD flags) {
  (void)This;
  (void)flags;
  return d3d_vbuf_create(desc, 1, (void **)out);
}

/* Calls cb for each depth buffer format. */
static HRESULT STDMETHODCALLTYPE obj7_EnumZBufferFormats(IDirect3D7 FAR *This, REFCLSID guid,
                                                         LPD3DENUMPIXELFORMATSCALLBACK cb,
                                                         LPVOID ctx) {
  return d3d_obj3_vtbl.EnumZBufferFormats(&OBJ7(This)->iface3, guid, cb, ctx);
}

/* softgfx keeps all the textures in system memory: there is nothing
 * to remove. */
static HRESULT STDMETHODCALLTYPE obj7_EvictManagedTextures(IDirect3D7 FAR *This) {
  (void)This;
  return D3D_OK;
}

const IDirect3D7Vtbl d3d_obj7_vtbl = {
    obj7_QueryInterface,     obj7_AddRef,  obj7_Release, obj7_EnumDevices, obj7_CreateDevice,
    obj7_CreateVertexBuffer, obj7_EnumZBufferFormats, obj7_EvictManagedTextures};

/* ---- State blocks ---- */

/* A light of a state block. */
typedef struct sb_light {
  DWORD index;
  int has_light; /* the block keeps the values of the light */
  int has_on;    /* the block keeps the on or off state of the light */
  D3DLIGHT7 l;
  int on;
} sb_light;

/* A state block: the states that it keeps and their values. */
struct d3d_sblock {
  DWORD rs[D3D_NUM_RS];
  BYTE rs_on[D3D_NUM_RS];
  DWORD tss[D3D_NUM_STAGES][D3D_NUM_TSS];
  BYTE tss_on[D3D_NUM_STAGES][D3D_NUM_TSS];
  d3d_texture *tex[D3D_NUM_STAGES]; /* one reference each */
  BYTE tex_on[D3D_NUM_STAGES];
  D3DMATRIX xf[D3D_NUM_XF];
  BYTE xf_on[D3D_NUM_XF];
  D3DMATERIAL7 mat;
  int mat_on;
  D3DVIEWPORT7 vp;
  int vp_on;
  float clip[D3D_MAX_CLIP][4];
  BYTE clip_on[D3D_MAX_CLIP];
  sb_light *lights;
  DWORD nlights, lcap;
  /* The textures of Direct3D 8 and 9 of the stages with tex_on: a stage
   * has its texture in tex or in xtex. One reference each. */
  d3dc_res *xtex[D3D_NUM_STAGES];
  /* The state of a newer interface (d3d_sb_ext), or NULL. */
  const d3d_sb_ext *ext;
  void *ext_user, *ext_data;
};

/* Adds a reference to the texture t (of a surface), if t is not
 * NULL. */
static void tex_addref(d3d_texture *t) {
  if (t)
    t->iface.lpVtbl->AddRef(&t->iface);
}

/* Removes a reference from the texture t, if t is not NULL. */
static void tex_release(d3d_texture *t) {
  if (t)
    t->iface.lpVtbl->Release(&t->iface);
}

/* Frees the state block b. */
static void sb_free(d3d_sblock *b) {
  int i;
  if (!b)
    return;
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    tex_release(b->tex[i]);
    d3dc_res_ref(b->xtex[i], 0);
  }
  if (b->ext && b->ext_data)
    b->ext->destroy(b->ext_user, b->ext_data);
  free(b->lights);
  free(b);
}

/* Makes an empty state block of dev, with the data of the newer
 * interface for the type t (0 for a recorded block). Gives NULL when no
 * memory is available. */
static d3d_sblock *sb_new(d3d_device *dev, DWORD t) {
  d3d_sblock *b = (d3d_sblock *)calloc(1, sizeof(*b));
  if (!b || !dev->sb_ext)
    return b;
  b->ext = dev->sb_ext;
  b->ext_user = dev->sb_user;
  b->ext_data = b->ext->create(b->ext_user, t);
  if (!b->ext_data) {
    free(b);
    return NULL;
  }
  return b;
}

/* Frees the state blocks of dev. */
void d3d_sblock_free_all(d3d_device *dev) {
  DWORD i;
  for (i = 0; i < dev->nsblocks; i++)
    sb_free(dev->sblocks[i]);
  free(dev->sblocks);
  dev->sblocks = NULL;
  dev->nsblocks = 0;
  sb_free(dev->rec);
  dev->rec = NULL;
}

/* Gives the light entry of the index i of the block b. Adds it when
 * add is 1. Gives NULL when there is no entry or no memory. */
static sb_light *sb_light_at(d3d_sblock *b, DWORD i, int add) {
  DWORD k;
  for (k = 0; k < b->nlights; k++)
    if (b->lights[k].index == i)
      return &b->lights[k];
  if (!add)
    return NULL;
  if (b->nlights == b->lcap) {
    DWORD cap = b->lcap ? b->lcap * 2 : 8;
    sb_light *n = (sb_light *)realloc(b->lights, cap * sizeof(*n));
    if (!n)
      return NULL;
    b->lights = n;
    b->lcap = cap;
  }
  memset(&b->lights[b->nlights], 0, sizeof(sb_light));
  b->lights[b->nlights].index = i;
  return &b->lights[b->nlights++];
}

/* Gives the state block of a handle, or NULL. */
static d3d_sblock *sb_get(d3d_device *dev, DWORD h) {
  if (!h || h > dev->nsblocks)
    return NULL;
  return dev->sblocks[h - 1];
}

/* Adds the block b to the device and gives its handle, or 0 when there
 * is no memory. */
static DWORD sb_add(d3d_device *dev, d3d_sblock *b) {
  DWORD i;
  d3d_sblock **n;
  for (i = 0; i < dev->nsblocks; i++) {
    if (!dev->sblocks[i]) {
      dev->sblocks[i] = b;
      return i + 1;
    }
  }
  n = (d3d_sblock **)realloc(dev->sblocks, (dev->nsblocks + 1) * sizeof(*n));
  if (!n)
    return 0;
  dev->sblocks = n;
  dev->sblocks[dev->nsblocks++] = b;
  return dev->nsblocks;
}

/* ---- The states of the device ---- */

/* Gives the entry of the light i of dev. Adds entries when add is 1.
 * Gives NULL when the light does not exist or there is no memory. */
static d3d_light7 *light_at(d3d_device *dev, DWORD i, int add) {
  if (i < dev->nlights7 && dev->lights7[i].set)
    return &dev->lights7[i];
  if (!add || i >= D3D_MAX_LIGHT7)
    return NULL;
  if (i >= dev->nlights7) {
    DWORD n = i + 1 > dev->nlights7 * 2 ? i + 1 : dev->nlights7 * 2;
    d3d_light7 *p = (d3d_light7 *)realloc(dev->lights7, n * sizeof(*p));
    if (!p)
      return NULL;
    memset(p + dev->nlights7, 0, (n - dev->nlights7) * sizeof(*p));
    dev->lights7 = p;
    dev->nlights7 = n;
  }
  return &dev->lights7[i];
}

/* Gives 1 when the light l is correct. */
static int light_ok(const D3DLIGHT7 *l) {
  if (l->dltType != D3DLIGHT_POINT && l->dltType != D3DLIGHT_SPOT &&
      l->dltType != D3DLIGHT_DIRECTIONAL)
    return 0;
  if (l->dvRange < 0.0f)
    return 0;
  if (l->dltType == D3DLIGHT_SPOT &&
      (l->dvTheta < 0.0f || l->dvPhi < 0.0f || l->dvTheta > l->dvPhi))
    return 0;
  return 1;
}

/* Sets the light i of dev. */
static HRESULT set_light(d3d_device *dev, DWORD i, const D3DLIGHT7 *l) {
  d3d_light7 *e = light_at(dev, i, 1);
  if (!e)
    return DDERR_OUTOFMEMORY;
  e->l = *l;
  e->set = 1;
  return D3D_OK;
}

/* Turns the light i of dev on or off. A light that does not exist
 * becomes a white directional light that points along z. */
static HRESULT light_enable(d3d_device *dev, DWORD i, int on) {
  d3d_light7 *e = light_at(dev, i, 1);
  if (!e)
    return DDERR_OUTOFMEMORY;
  if (!e->set) {
    memset(&e->l, 0, sizeof(e->l));
    e->l.dltType = D3DLIGHT_DIRECTIONAL;
    e->l.dcvDiffuse.r = e->l.dcvDiffuse.g = e->l.dcvDiffuse.b = 1.0f;
    e->l.dvDirection.z = 1.0f;
    e->set = 1;
  }
  e->on = on != 0;
  return D3D_OK;
}

/* Sets the texture of a stage from a surface (NULL removes the
 * texture). */
static HRESULT set_texture_surface(d3d_device *dev, DWORD stage, dd_surface *s) {
  void *p;
  d3d_texture *t;
  HRESULT hr;
  if (!s)
    return d3d_device_set_texture(dev, stage, NULL);
  hr = d3d_texture_query(s, 0, &p);
  if (FAILED(hr))
    return hr;
  t = d3d_texture_from(p);
  hr = d3d_device_set_texture(dev, stage, t);
  tex_release(t);
  return hr;
}

/* The render states of the pixels and of the vertices (D3DSBT_). */
static const BYTE pixel_rs[] = {
    D3DRENDERSTATE_ANTIALIAS,        D3DRENDERSTATE_TEXTUREPERSPECTIVE,
    D3DRENDERSTATE_ZENABLE,          D3DRENDERSTATE_FILLMODE,
    D3DRENDERSTATE_SHADEMODE,        D3DRENDERSTATE_LINEPATTERN,
    D3DRENDERSTATE_ZWRITEENABLE,     D3DRENDERSTATE_ALPHATESTENABLE,
    D3DRENDERSTATE_LASTPIXEL,        D3DRENDERSTATE_SRCBLEND,
    D3DRENDERSTATE_DESTBLEND,        D3DRENDERSTATE_ZFUNC,
    D3DRENDERSTATE_ALPHAREF,         D3DRENDERSTATE_ALPHAFUNC,
    D3DRENDERSTATE_DITHERENABLE,     D3DRENDERSTATE_ALPHABLENDENABLE,
    D3DRENDERSTATE_COLORKEYENABLE,   D3DRENDERSTATE_EDGEANTIALIAS,
    D3DRENDERSTATE_ZBIAS,            D3DRENDERSTATE_FOGSTART,
    D3DRENDERSTATE_FOGEND,           D3DRENDERSTATE_FOGDENSITY,
    D3DRENDERSTATE_STENCILENABLE,    D3DRENDERSTATE_STENCILFAIL,
    D3DRENDERSTATE_STENCILZFAIL,     D3DRENDERSTATE_STENCILPASS,
    D3DRENDERSTATE_STENCILFUNC,      D3DRENDERSTATE_STENCILREF,
    D3DRENDERSTATE_STENCILMASK,      D3DRENDERSTATE_STENCILWRITEMASK,
    D3DRENDERSTATE_TEXTUREFACTOR,    D3DRENDERSTATE_WRAP0,
    D3DRENDERSTATE_WRAP0 + 1,        D3DRENDERSTATE_WRAP0 + 2,
    D3DRENDERSTATE_WRAP0 + 3,        D3DRENDERSTATE_WRAP0 + 4,
    D3DRENDERSTATE_WRAP0 + 5,        D3DRENDERSTATE_WRAP0 + 6,
    D3DRENDERSTATE_WRAP0 + 7,        D3DRENDERSTATE_COLORKEYBLENDENABLE,
    /* Direct3D 8 and 9. */
    SGFX_RS_MULTISAMPLEANTIALIAS,     SGFX_RS_MULTISAMPLEMASK,
    SGFX_RS_COLORWRITEENABLE,         SGFX_RS_BLENDOP,
    174, 175, 176, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195,
    198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209};
static const BYTE vertex_rs[] = {
    D3DRENDERSTATE_SHADEMODE,         D3DRENDERSTATE_SPECULARENABLE,
    D3DRENDERSTATE_CULLMODE,          D3DRENDERSTATE_FOGENABLE,
    D3DRENDERSTATE_FOGCOLOR,          D3DRENDERSTATE_FOGTABLEMODE,
    D3DRENDERSTATE_FOGSTART,          D3DRENDERSTATE_FOGEND,
    D3DRENDERSTATE_FOGDENSITY,        D3DRENDERSTATE_RANGEFOGENABLE,
    D3DRENDERSTATE_CLIPPING,          D3DRENDERSTATE_LIGHTING,
    D3DRENDERSTATE_EXTENTS,           D3DRENDERSTATE_AMBIENT,
    D3DRENDERSTATE_FOGVERTEXMODE,     D3DRENDERSTATE_COLORVERTEX,
    D3DRENDERSTATE_LOCALVIEWER,       D3DRENDERSTATE_NORMALIZENORMALS,
    D3DRENDERSTATE_DIFFUSEMATERIALSOURCE, D3DRENDERSTATE_SPECULARMATERIALSOURCE,
    D3DRENDERSTATE_AMBIENTMATERIALSOURCE, D3DRENDERSTATE_EMISSIVEMATERIALSOURCE,
    D3DRENDERSTATE_VERTEXBLEND,       D3DRENDERSTATE_CLIPPLANEENABLE,
    /* Direct3D 8 and 9. */
    153, 154, 155, 156, 157, 158, 159, 160, 163, 164, 166, 167, 170, 172, 173,
    178, 179, 180, 181, 182, 183, 184};

/* Copies the values of the states that the block b keeps from dev. */
static void sb_capture(d3d_device *dev, d3d_sblock *b) {
  int i, j;
  DWORD k;
  for (i = 0; i < D3D_NUM_RS; i++)
    if (b->rs_on[i])
      b->rs[i] = dev->rs[i];
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    for (j = 0; j < D3D_NUM_TSS; j++)
      if (b->tss_on[i][j])
        b->tss[i][j] = dev->tss[i][j];
    if (b->tex_on[i]) {
      tex_addref(dev->stage_tex[i]);
      tex_release(b->tex[i]);
      b->tex[i] = dev->stage_tex[i];
      d3dc_res_ref(dev->stage_x[i], 1);
      d3dc_res_ref(b->xtex[i], 0);
      b->xtex[i] = dev->stage_x[i];
    }
  }
  if (b->ext)
    b->ext->capture(b->ext_user, b->ext_data);
  for (i = 0; i < D3D_NUM_XF; i++) {
    D3DMATRIX *m = d3d_device_xform(dev, (DWORD)i);
    if (b->xf_on[i] && m)
      b->xf[i] = *m;
  }
  if (b->mat_on)
    b->mat = dev->mat7;
  if (b->vp_on)
    b->vp = dev->vp7;
  for (i = 0; i < D3D_MAX_CLIP; i++)
    if (b->clip_on[i])
      memcpy(b->clip[i], dev->clip_plane[i], sizeof(b->clip[i]));
  for (k = 0; k < b->nlights; k++) {
    sb_light *e = &b->lights[k];
    d3d_light7 *l = light_at(dev, e->index, 0);
    if (!l)
      continue;
    if (e->has_light)
      e->l = l->l;
    if (e->has_on)
      e->on = l->on;
  }
}

/* Sets the states that the block b keeps in dev. */
static void sb_apply(d3d_device *dev, const d3d_sblock *b) {
  int i, j;
  DWORD k;
  for (i = 0; i < D3D_NUM_RS; i++)
    if (b->rs_on[i])
      d3d_device_set_rs(dev, (DWORD)i, b->rs[i]);
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    for (j = 0; j < D3D_NUM_TSS; j++)
      if (b->tss_on[i][j])
        d3d_device_set_tss(dev, (DWORD)i, (DWORD)j, b->tss[i][j]);
    if (b->tex_on[i]) {
      d3d_device_set_texture(dev, (DWORD)i, b->tex[i]);
      d3d_device_set_xtex(dev, (DWORD)i, b->xtex[i]);
    }
  }
  if (b->ext)
    b->ext->apply(b->ext_user, b->ext_data);
  for (i = 0; i < D3D_NUM_XF; i++) {
    D3DMATRIX *m = d3d_device_xform(dev, (DWORD)i);
    if (b->xf_on[i] && m)
      *m = b->xf[i];
  }
  if (b->mat_on)
    dev->mat7 = b->mat;
  if (b->vp_on)
    dev->vp7 = b->vp;
  for (i = 0; i < D3D_MAX_CLIP; i++)
    if (b->clip_on[i])
      memcpy(dev->clip_plane[i], b->clip[i], sizeof(b->clip[i]));
  for (k = 0; k < b->nlights; k++) {
    const sb_light *e = &b->lights[k];
    if (e->has_light)
      set_light(dev, e->index, &e->l);
    if (e->has_on)
      light_enable(dev, e->index, e->on);
  }
}

/* Marks the states of the type t in the block b. */
static void sb_mark(d3d_device *dev, d3d_sblock *b, D3DSTATEBLOCKTYPE t) {
  int i, j;
  DWORD k;
  int all = t == D3DSBT_ALL, pixel = all || t == D3DSBT_PIXELSTATE,
      vertex = all || t == D3DSBT_VERTEXSTATE;
  if (all) {
    for (i = 1; i < D3D_NUM_RS; i++)
      b->rs_on[i] = 1;
  } else if (pixel) {
    for (k = 0; k < sizeof(pixel_rs); k++)
      b->rs_on[pixel_rs[k]] = 1;
  } else {
    for (k = 0; k < sizeof(vertex_rs); k++)
      b->rs_on[vertex_rs[k]] = 1;
  }
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    for (j = 1; j < D3D_NUM_TSS; j++) {
      int v = j == D3DTSS_TEXCOORDINDEX || j == D3DTSS_TEXTURETRANSFORMFLAGS;
      if (all || (vertex && v) || (pixel && !v))
        b->tss_on[i][j] = 1;
    }
    if (all)
      b->tex_on[i] = 1;
  }
  if (all) {
    for (i = 0; i < D3D_NUM_XF; i++)
      if (d3d_device_xform(dev, (DWORD)i))
        b->xf_on[i] = 1;
    b->mat_on = 1;
    b->vp_on = 1;
    for (i = 0; i < D3D_MAX_CLIP; i++)
      b->clip_on[i] = 1;
  }
  if (vertex) {
    for (k = 0; k < dev->nlights7; k++) {
      sb_light *e;
      if (!dev->lights7[k].set)
        continue;
      e = sb_light_at(b, k, 1);
      if (e)
        e->has_light = e->has_on = 1;
    }
  }
}

/* ---- IDirect3DDevice7 ---- */

/* Gives the IDirect3DDevice2 pointer of an IDirect3DDevice7 pointer. */
#define D2(p) (&DEV7(p)->iface)

/* Gives the device of an IDirect3DDevice7 pointer of softgfx, or
 * NULL. */
d3d_device *d3d_device_from7(const void FAR *p) {
  const IDirect3DDevice7 FAR *i = (const IDirect3DDevice7 FAR *)p;
  if (!i || i->lpVtbl != (const void *)&d3d_dev7_vtbl)
    return NULL;
  return DEV7(i);
}

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE dev7_QueryInterface(IDirect3DDevice7 FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_dev2_vtbl.QueryInterface(D2(This), riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE dev7_AddRef(IDirect3DDevice7 FAR *This) {
  return d3d_dev2_vtbl.AddRef(D2(This));
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE dev7_Release(IDirect3DDevice7 FAR *This) {
  return d3d_dev2_vtbl.Release(D2(This));
}

/* Gives the description of the device. */
static HRESULT STDMETHODCALLTYPE dev7_GetCaps(IDirect3DDevice7 FAR *This, LPD3DDEVICEDESC7 d) {
  if (!d)
    return DDERR_INVALIDPARAMS;
  desc7(d, &DEV7(This)->guid7);
  return D3D_OK;
}

/* Calls cb for the pixel format of each texture format. */
static HRESULT STDMETHODCALLTYPE dev7_EnumTextureFormats(IDirect3DDevice7 FAR *This,
                                                        LPD3DENUMPIXELFORMATSCALLBACK cb,
                                                        LPVOID ctx) {
  return d3d_dev3_vtbl.EnumTextureFormats(&DEV7(This)->iface3, cb, ctx);
}

/* Starts a scene. */
static HRESULT STDMETHODCALLTYPE dev7_BeginScene(IDirect3DDevice7 FAR *This) {
  return d3d_dev2_vtbl.BeginScene(D2(This));
}

/* Ends a scene. */
static HRESULT STDMETHODCALLTYPE dev7_EndScene(IDirect3DDevice7 FAR *This) {
  return d3d_dev2_vtbl.EndScene(D2(This));
}

/* Gives the IDirect3D7 interface of the Direct3D object. */
static HRESULT STDMETHODCALLTYPE dev7_GetDirect3D(IDirect3DDevice7 FAR *This,
                                                  LPDIRECT3D7 FAR *out) {
  d3d_device *dev = DEV7(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  d3d_obj2_vtbl.AddRef(&dev->d3d->iface);
  *out = &dev->d3d->iface7;
  return D3D_OK;
}

/* Changes the render target. The viewport becomes the full render
 * target. */
static HRESULT STDMETHODCALLTYPE dev7_SetRenderTarget(IDirect3DDevice7 FAR *This,
                                                      LPDIRECTDRAWSURFACE7 surf, DWORD flags) {
  d3d_device *dev = DEV7(This);
  dd_surface *s = DD_SURF(surf);
  HRESULT hr;
  if (!s)
    return DDERR_INVALIDPARAMS;
  hr = d3d_dev2_vtbl.SetRenderTarget(D2(This), &s->iface1, flags);
  if (FAILED(hr))
    return hr;
  dev->vp7.dwX = dev->vp7.dwY = 0;
  dev->vp7.dwWidth = (DWORD)s->bits.width;
  dev->vp7.dwHeight = (DWORD)s->bits.height;
  return D3D_OK;
}

/* Gives the render target as IDirectDrawSurface7, with one more
 * reference. */
static HRESULT STDMETHODCALLTYPE dev7_GetRenderTarget(IDirect3DDevice7 FAR *This,
                                                      LPDIRECTDRAWSURFACE7 FAR *out) {
  d3d_device *dev = DEV7(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!dev->rt)
    return DDERR_GENERIC;
  dev->rt->iface7.lpVtbl->AddRef(&dev->rt->iface7);
  *out = &dev->rt->iface7;
  return D3D_OK;
}

/* Clears rectangles of the viewport: the color, the depth and the
 * stencil values. With no rectangles, clears the full viewport. */
static HRESULT STDMETHODCALLTYPE dev7_Clear(IDirect3DDevice7 FAR *This, DWORD count,
                                            LPD3DRECT rects, DWORD flags, D3DCOLOR color,
                                            D3DVALUE z, DWORD stencil) {
  d3d_device *dev = DEV7(This);
  D3DVIEWPORT2 vp;
  D3DRECT full;
  d3d_device_viewport(dev, &vp);
  if ((flags & D3DCLEAR_ZBUFFER) && !dev->rt->zbuffer)
    return D3DERR_ZBUFFER_NOTPRESENT;
  if (!count || !rects) {
    if (count)
      return DDERR_INVALIDPARAMS;
    full.x1 = (LONG)vp.dwX;
    full.y1 = (LONG)vp.dwY;
    full.x2 = (LONG)(vp.dwX + vp.dwWidth);
    full.y2 = (LONG)(vp.dwY + vp.dwHeight);
    rects = &full;
    count = 1;
  }
  return d3d_device_clear2(dev, &vp, count, rects, flags, color, z, stencil);
}

/* Changes a transform. */
static HRESULT STDMETHODCALLTYPE dev7_SetTransform(IDirect3DDevice7 FAR *This,
                                                   D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  d3d_device *dev = DEV7(This);
  D3DMATRIX *x = d3d_device_xform(dev, (DWORD)t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    dev->rec->xf[t] = *m;
    dev->rec->xf_on[t] = 1;
    return D3D_OK;
  }
  *x = *m;
  return D3D_OK;
}

/* Gives a transform. */
static HRESULT STDMETHODCALLTYPE dev7_GetTransform(IDirect3DDevice7 FAR *This,
                                                   D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  D3DMATRIX *x = d3d_device_xform(DEV7(This), (DWORD)t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  *m = *x;
  return D3D_OK;
}

/* Multiplies a transform: T = M * T. */
static HRESULT STDMETHODCALLTYPE dev7_MultiplyTransform(IDirect3DDevice7 FAR *This,
                                                        D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  D3DMATRIX *x = d3d_device_xform(DEV7(This), (DWORD)t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  d3d_mat_mul(x, m, x);
  return D3D_OK;
}

/* Sets the viewport. It must be in the render target. */
static HRESULT STDMETHODCALLTYPE dev7_SetViewport(IDirect3DDevice7 FAR *This, LPD3DVIEWPORT7 v) {
  d3d_device *dev = DEV7(This);
  if (!v || !v->dwWidth || !v->dwHeight)
    return DDERR_INVALIDPARAMS;
  if (v->dwX > (DWORD)dev->rt->bits.width || v->dwWidth > (DWORD)dev->rt->bits.width - v->dwX ||
      v->dwY > (DWORD)dev->rt->bits.height ||
      v->dwHeight > (DWORD)dev->rt->bits.height - v->dwY)
    return DDERR_INVALIDPARAMS;
  if (v->dvMinZ < 0.0f || v->dvMaxZ > 1.0f || v->dvMinZ > v->dvMaxZ)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    dev->rec->vp = *v;
    dev->rec->vp_on = 1;
    return D3D_OK;
  }
  dev->vp7 = *v;
  return D3D_OK;
}

/* Gives the viewport. */
static HRESULT STDMETHODCALLTYPE dev7_GetViewport(IDirect3DDevice7 FAR *This, LPD3DVIEWPORT7 v) {
  if (!v)
    return DDERR_INVALIDPARAMS;
  *v = DEV7(This)->vp7;
  return D3D_OK;
}

/* Sets the material of the lights. */
static HRESULT STDMETHODCALLTYPE dev7_SetMaterial(IDirect3DDevice7 FAR *This, LPD3DMATERIAL7 m) {
  d3d_device *dev = DEV7(This);
  if (!m)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    dev->rec->mat = *m;
    dev->rec->mat_on = 1;
    return D3D_OK;
  }
  dev->mat7 = *m;
  return D3D_OK;
}

/* Gives the material of the lights. */
static HRESULT STDMETHODCALLTYPE dev7_GetMaterial(IDirect3DDevice7 FAR *This, LPD3DMATERIAL7 m) {
  if (!m)
    return DDERR_INVALIDPARAMS;
  *m = DEV7(This)->mat7;
  return D3D_OK;
}

/* Sets the light i. The light stays off until LightEnable turns it
 * on. */
static HRESULT STDMETHODCALLTYPE dev7_SetLight(IDirect3DDevice7 FAR *This, DWORD i,
                                               LPD3DLIGHT7 l) {
  d3d_device *dev = DEV7(This);
  if (!l || !light_ok(l) || i >= D3D_MAX_LIGHT7)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    sb_light *e = sb_light_at(dev->rec, i, 1);
    if (!e)
      return DDERR_OUTOFMEMORY;
    e->l = *l;
    e->has_light = 1;
    return D3D_OK;
  }
  return set_light(dev, i, l);
}

/* Gives the light i. */
static HRESULT STDMETHODCALLTYPE dev7_GetLight(IDirect3DDevice7 FAR *This, DWORD i,
                                               LPD3DLIGHT7 l) {
  d3d_light7 *e = light_at(DEV7(This), i, 0);
  if (!l || !e)
    return DDERR_INVALIDPARAMS;
  *l = e->l;
  return D3D_OK;
}

/* Changes a render state. */
static HRESULT STDMETHODCALLTYPE dev7_SetRenderState(IDirect3DDevice7 FAR *This,
                                                     D3DRENDERSTATETYPE t, DWORD v) {
  d3d_device *dev = DEV7(This);
  if (t < 1 || t >= D3D_NUM_RS7)
    return DDERR_INVALIDPARAMS;
  if (dev->rec)
    return d3d_device_set_rs_rec(dev, (DWORD)t, v);
  return d3d_dev2_vtbl.SetRenderState(D2(This), t, v);
}

/* Changes the render state t of dev (any state of D3D_NUM_RS), or of
 * the block that dev records. */
HRESULT d3d_device_set_rs_rec(d3d_device *dev, DWORD t, DWORD v) {
  if (t < 1 || t >= D3D_NUM_RS)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    dev->rec->rs[t] = v;
    dev->rec->rs_on[t] = 1;
    return D3D_OK;
  }
  d3d_device_set_rs(dev, t, v);
  return D3D_OK;
}

/* Changes the state t of the texture stage stage of dev (any state of
 * D3D_NUM_TSS), or of the block that dev records. */
HRESULT d3d_device_set_tss_rec(d3d_device *dev, DWORD stage, DWORD t, DWORD v) {
  if (stage >= D3D_NUM_STAGES || t < 1 || t >= D3D_NUM_TSS)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    dev->rec->tss[stage][t] = v;
    dev->rec->tss_on[stage][t] = 1;
    return D3D_OK;
  }
  return d3d_device_set_tss(dev, stage, t, v);
}

/* Sets the texture of Direct3D 8 or 9 t (NULL for none) of the stage
 * stage of dev, or of the block that dev records. */
HRESULT d3d_device_set_xtex(d3d_device *dev, DWORD stage, d3dc_res *t) {
  d3dc_res **slot;
  if (stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    slot = &dev->rec->xtex[stage];
    dev->rec->tex_on[stage] = 1;
  } else {
    slot = &dev->stage_x[stage];
  }
  if (*slot == t)
    return D3D_OK;
  d3dc_res_ref(t, 1);
  d3dc_res_ref(*slot, 0);
  *slot = t;
  return D3D_OK;
}

/* Gives a render state. */
static HRESULT STDMETHODCALLTYPE dev7_GetRenderState(IDirect3DDevice7 FAR *This,
                                                     D3DRENDERSTATETYPE t, LPDWORD v) {
  return d3d_dev2_vtbl.GetRenderState(D2(This), t, v);
}

/* Starts to record a state block. The Set methods then change the
 * block and not the device. */
static HRESULT STDMETHODCALLTYPE dev7_BeginStateBlock(IDirect3DDevice7 FAR *This) {
  d3d_device *dev = DEV7(This);
  if (dev->rec)
    return D3DERR_INBEGINSTATEBLOCK;
  dev->rec = sb_new(dev, 0);
  return dev->rec ? D3D_OK : DDERR_OUTOFMEMORY;
}

/* Stops the recording and gives the handle of the state block. */
static HRESULT STDMETHODCALLTYPE dev7_EndStateBlock(IDirect3DDevice7 FAR *This, LPDWORD h) {
  d3d_device *dev = DEV7(This);
  DWORD n;
  if (!h)
    return DDERR_INVALIDPARAMS;
  if (!dev->rec)
    return D3DERR_NOTINBEGINSTATEBLOCK;
  n = sb_add(dev, dev->rec);
  if (!n)
    return DDERR_OUTOFMEMORY;
  dev->rec = NULL;
  *h = n;
  return D3D_OK;
}

/* softgfx sends the pixels of a texture to softgl when it draws: there
 * is nothing to do. */
static HRESULT STDMETHODCALLTYPE dev7_PreLoad(IDirect3DDevice7 FAR *This,
                                              LPDIRECTDRAWSURFACE7 s) {
  (void)This;
  return DD_SURF(s) ? D3D_OK : DDERR_INVALIDPARAMS;
}

/* Draws a primitive of n vertices of the format fvf. */
static HRESULT STDMETHODCALLTYPE dev7_DrawPrimitive(IDirect3DDevice7 FAR *This,
                                                    D3DPRIMITIVETYPE pt, DWORD fvf, LPVOID v,
                                                    DWORD n, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr = d3d_vsrc_fvf(&src, fvf, v, n);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of nv vertices of the format fvf. */
static HRESULT STDMETHODCALLTYPE dev7_DrawIndexedPrimitive(IDirect3DDevice7 FAR *This,
                                                           D3DPRIMITIVETYPE pt, DWORD fvf,
                                                           LPVOID v, DWORD nv, LPWORD idx,
                                                           DWORD ni, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = d3d_vsrc_fvf(&src, fvf, v, nv);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, idx, ni, flags);
}

/* Keeps the clip status. */
static HRESULT STDMETHODCALLTYPE dev7_SetClipStatus(IDirect3DDevice7 FAR *This,
                                                    LPD3DCLIPSTATUS c) {
  return d3d_dev2_vtbl.SetClipStatus(D2(This), c);
}

/* Gives the clip status. */
static HRESULT STDMETHODCALLTYPE dev7_GetClipStatus(IDirect3DDevice7 FAR *This,
                                                    LPD3DCLIPSTATUS c) {
  return d3d_dev2_vtbl.GetClipStatus(D2(This), c);
}

/* Draws a primitive of n vertices whose values are in separate
 * arrays. */
static HRESULT STDMETHODCALLTYPE dev7_DrawPrimitiveStrided(IDirect3DDevice7 FAR *This,
                                                           D3DPRIMITIVETYPE pt, DWORD fvf,
                                                           LPD3DDRAWPRIMITIVESTRIDEDDATA d,
                                                           DWORD n, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr = d3d_vsrc_strided(&src, fvf, d, n);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of nv vertices whose values are in
 * separate arrays. */
static HRESULT STDMETHODCALLTYPE dev7_DrawIndexedPrimitiveStrided(
    IDirect3DDevice7 FAR *This, D3DPRIMITIVETYPE pt, DWORD fvf, LPD3DDRAWPRIMITIVESTRIDEDDATA d,
    DWORD nv, LPWORD idx, DWORD ni, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = d3d_vsrc_strided(&src, fvf, d, nv);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, idx, ni, flags);
}

/* Fills src for n vertices of the buffer b, from the vertex start. */
static HRESULT vb_range(LPDIRECT3DVERTEXBUFFER7 b, DWORD start, DWORD n, d3d_vsrc *src) {
  d3d_vbuf *vb = d3d_vbuf_from(b);
  if (!vb)
    return DDERR_INVALIDPARAMS;
  if (vb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  if (start > vb->count || n > vb->count - start)
    return DDERR_INVALIDPARAMS;
  return d3d_vsrc_fvf(src, vb->fvf, vb->data + (size_t)start * vb->stride, n);
}

/* Draws n vertices of a vertex buffer, from the vertex start. */
static HRESULT STDMETHODCALLTYPE dev7_DrawPrimitiveVB(IDirect3DDevice7 FAR *This,
                                                      D3DPRIMITIVETYPE pt,
                                                      LPDIRECT3DVERTEXBUFFER7 b, DWORD start,
                                                      DWORD n, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr = vb_range(b, start, n, &src);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of nv vertices of a vertex buffer, from
 * the vertex start. Index 0 is the vertex start. */
static HRESULT STDMETHODCALLTYPE dev7_DrawIndexedPrimitiveVB(IDirect3DDevice7 FAR *This,
                                                             D3DPRIMITIVETYPE pt,
                                                             LPDIRECT3DVERTEXBUFFER7 b,
                                                             DWORD start, DWORD nv, LPWORD idx,
                                                             DWORD ni, DWORD flags) {
  d3d_vsrc src;
  HRESULT hr;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = vb_range(b, start, nv, &src);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(DEV7(This), pt, &src, idx, ni, flags);
}

/* Gives the clip status bits of n spheres for the view volume. */
static HRESULT STDMETHODCALLTYPE dev7_ComputeSphereVisibility(IDirect3DDevice7 FAR *This,
                                                              LPD3DVECTOR c, LPD3DVALUE r,
                                                              DWORD n, DWORD flags,
                                                              LPDWORD out) {
  return d3d_dev3_vtbl.ComputeSphereVisibility(&DEV7(This)->iface3, c, r, n, flags, out);
}

/* Gives the texture surface of a stage, with one more reference. */
static HRESULT STDMETHODCALLTYPE dev7_GetTexture(IDirect3DDevice7 FAR *This, DWORD stage,
                                                 LPDIRECTDRAWSURFACE7 FAR *out) {
  d3d_device *dev = DEV7(This);
  d3d_texture *t;
  if (!out || stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  t = dev->stage_tex[stage];
  *out = NULL;
  if (t) {
    t->surf->iface7.lpVtbl->AddRef(&t->surf->iface7);
    *out = &t->surf->iface7;
  }
  return D3D_OK;
}

/* Sets the texture surface of a stage. NULL removes the texture. */
static HRESULT STDMETHODCALLTYPE dev7_SetTexture(IDirect3DDevice7 FAR *This, DWORD stage,
                                                 LPDIRECTDRAWSURFACE7 surf) {
  d3d_device *dev = DEV7(This);
  dd_surface *s = DD_SURF(surf);
  if ((surf && !s) || stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    d3d_texture *t = NULL;
    if (s) {
      void *p;
      HRESULT hr = d3d_texture_query(s, 0, &p);
      if (FAILED(hr))
        return hr;
      t = d3d_texture_from(p);
    }
    tex_release(dev->rec->tex[stage]);
    dev->rec->tex[stage] = t; /* the reference of d3d_texture_query */
    dev->rec->tex_on[stage] = 1;
    return D3D_OK;
  }
  return set_texture_surface(dev, stage, s);
}

/* Gives a state of a texture stage. */
static HRESULT STDMETHODCALLTYPE dev7_GetTextureStageState(IDirect3DDevice7 FAR *This, DWORD stage,
                                                           D3DTEXTURESTAGESTATETYPE t,
                                                           LPDWORD v) {
  return d3d_dev3_vtbl.GetTextureStageState(&DEV7(This)->iface3, stage, t, v);
}

/* Changes a state of a texture stage. */
static HRESULT STDMETHODCALLTYPE dev7_SetTextureStageState(IDirect3DDevice7 FAR *This, DWORD stage,
                                                           D3DTEXTURESTAGESTATETYPE t, DWORD v) {
  d3d_device *dev = DEV7(This);
  if (stage >= D3D_NUM_STAGES || t < 1 || t >= D3D_NUM_TSS7)
    return DDERR_INVALIDPARAMS;
  return d3d_device_set_tss_rec(dev, stage, (DWORD)t, v);
}

/* Tells if softgfx can draw with the texture stages in one pass. */
static HRESULT STDMETHODCALLTYPE dev7_ValidateDevice(IDirect3DDevice7 FAR *This, LPDWORD passes) {
  return d3d_dev3_vtbl.ValidateDevice(&DEV7(This)->iface3, passes);
}

/* Sets the states of a state block in the device. */
static HRESULT STDMETHODCALLTYPE dev7_ApplyStateBlock(IDirect3DDevice7 FAR *This, DWORD h) {
  d3d_device *dev = DEV7(This);
  d3d_sblock *b;
  if (dev->rec)
    return D3DERR_INBEGINSTATEBLOCK;
  b = sb_get(dev, h);
  if (!b)
    return D3DERR_INVALIDSTATEBLOCK;
  sb_apply(dev, b);
  return D3D_OK;
}

/* Copies the values of the device to the states of a state block. */
static HRESULT STDMETHODCALLTYPE dev7_CaptureStateBlock(IDirect3DDevice7 FAR *This, DWORD h) {
  d3d_device *dev = DEV7(This);
  d3d_sblock *b;
  if (dev->rec)
    return D3DERR_INBEGINSTATEBLOCK;
  b = sb_get(dev, h);
  if (!b)
    return D3DERR_INVALIDSTATEBLOCK;
  sb_capture(dev, b);
  return D3D_OK;
}

/* Deletes a state block. */
static HRESULT STDMETHODCALLTYPE dev7_DeleteStateBlock(IDirect3DDevice7 FAR *This, DWORD h) {
  d3d_device *dev = DEV7(This);
  d3d_sblock *b;
  if (dev->rec)
    return D3DERR_INBEGINSTATEBLOCK;
  b = sb_get(dev, h);
  if (!b)
    return D3DERR_INVALIDSTATEBLOCK;
  sb_free(b);
  dev->sblocks[h - 1] = NULL;
  return D3D_OK;
}

/* Makes a state block with the states of the type t and their values
 * now. */
static HRESULT STDMETHODCALLTYPE dev7_CreateStateBlock(IDirect3DDevice7 FAR *This,
                                                       D3DSTATEBLOCKTYPE t, LPDWORD h) {
  d3d_device *dev = DEV7(This);
  d3d_sblock *b;
  DWORD n;
  if (!h)
    return DDERR_INVALIDPARAMS;
  if (t != D3DSBT_ALL && t != D3DSBT_PIXELSTATE && t != D3DSBT_VERTEXSTATE)
    return DDERR_INVALIDPARAMS;
  if (dev->rec)
    return D3DERR_INBEGINSTATEBLOCK;
  b = sb_new(dev, (DWORD)t);
  if (!b)
    return DDERR_OUTOFMEMORY;
  sb_mark(dev, b, t);
  sb_capture(dev, b);
  n = sb_add(dev, b);
  if (!n) {
    sb_free(b);
    return DDERR_OUTOFMEMORY;
  }
  *h = n;
  return D3D_OK;
}

/* Copies the rectangle r (NULL: all) of the texture src to the point p
 * (NULL: 0, 0) of the texture dst. */
static HRESULT STDMETHODCALLTYPE dev7_Load(IDirect3DDevice7 FAR *This, LPDIRECTDRAWSURFACE7 dst,
                                           LPPOINT p, LPDIRECTDRAWSURFACE7 src, LPRECT r,
                                           DWORD flags) {
  dd_surface *d = DD_SURF(dst), *s = DD_SURF(src);
  RECT sr, dr;
  (void)This;
  (void)flags;
  if (!d || !s)
    return DDERR_INVALIDPARAMS;
  if (r) {
    sr = *r;
  } else {
    sr.left = sr.top = 0;
    sr.right = s->bits.width;
    sr.bottom = s->bits.height;
  }
  dr.left = p ? p->x : 0;
  dr.top = p ? p->y : 0;
  dr.right = dr.left + (sr.right - sr.left);
  dr.bottom = dr.top + (sr.bottom - sr.top);
  return d->iface7.lpVtbl->Blt(&d->iface7, &dr, &s->iface7, &sr, DDBLT_WAIT, NULL);
}

/* Turns the light i on or off. */
static HRESULT STDMETHODCALLTYPE dev7_LightEnable(IDirect3DDevice7 FAR *This, DWORD i, BOOL on) {
  d3d_device *dev = DEV7(This);
  if (i >= D3D_MAX_LIGHT7)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    sb_light *e = sb_light_at(dev->rec, i, 1);
    if (!e)
      return DDERR_OUTOFMEMORY;
    e->on = on != 0;
    e->has_on = 1;
    return D3D_OK;
  }
  return light_enable(dev, i, on);
}

/* Tells if the light i is on. */
static HRESULT STDMETHODCALLTYPE dev7_GetLightEnable(IDirect3DDevice7 FAR *This, DWORD i,
                                                     BOOL FAR *on) {
  d3d_light7 *e = light_at(DEV7(This), i, 0);
  if (!on || !e)
    return DDERR_INVALIDPARAMS;
  *on = e->on ? TRUE : FALSE;
  return D3D_OK;
}

/* Sets the user clip plane i (a, b, c, d in world space). A point is
 * in when a x + b y + c z + d >= 0. */
static HRESULT STDMETHODCALLTYPE dev7_SetClipPlane(IDirect3DDevice7 FAR *This, DWORD i,
                                                   D3DVALUE FAR *pl) {
  d3d_device *dev = DEV7(This);
  if (!pl || i >= D3D_MAX_CLIP)
    return DDERR_INVALIDPARAMS;
  if (dev->rec) {
    memcpy(dev->rec->clip[i], pl, sizeof(dev->rec->clip[i]));
    dev->rec->clip_on[i] = 1;
    return D3D_OK;
  }
  memcpy(dev->clip_plane[i], pl, sizeof(dev->clip_plane[i]));
  return D3D_OK;
}

/* Gives the user clip plane i. */
static HRESULT STDMETHODCALLTYPE dev7_GetClipPlane(IDirect3DDevice7 FAR *This, DWORD i,
                                                   D3DVALUE FAR *pl) {
  d3d_device *dev = DEV7(This);
  if (!pl || i >= D3D_MAX_CLIP)
    return DDERR_INVALIDPARAMS;
  memcpy(pl, dev->clip_plane[i], sizeof(dev->clip_plane[i]));
  return D3D_OK;
}

/* softgfx has no statistics of the texture manager: gives S_FALSE and
 * zeros. */
static HRESULT STDMETHODCALLTYPE dev7_GetInfo(IDirect3DDevice7 FAR *This, DWORD id, LPVOID data,
                                              DWORD size) {
  (void)This;
  (void)id;
  if (data && size)
    memset(data, 0, size);
  return S_FALSE;
}

const IDirect3DDevice7Vtbl d3d_dev7_vtbl = {
    dev7_QueryInterface,         dev7_AddRef,
    dev7_Release,                dev7_GetCaps,
    dev7_EnumTextureFormats,     dev7_BeginScene,
    dev7_EndScene,               dev7_GetDirect3D,
    dev7_SetRenderTarget,        dev7_GetRenderTarget,
    dev7_Clear,                  dev7_SetTransform,
    dev7_GetTransform,           dev7_SetViewport,
    dev7_MultiplyTransform,      dev7_GetViewport,
    dev7_SetMaterial,            dev7_GetMaterial,
    dev7_SetLight,               dev7_GetLight,
    dev7_SetRenderState,         dev7_GetRenderState,
    dev7_BeginStateBlock,        dev7_EndStateBlock,
    dev7_PreLoad,                dev7_DrawPrimitive,
    dev7_DrawIndexedPrimitive,   dev7_SetClipStatus,
    dev7_GetClipStatus,          dev7_DrawPrimitiveStrided,
    dev7_DrawIndexedPrimitiveStrided, dev7_DrawPrimitiveVB,
    dev7_DrawIndexedPrimitiveVB, dev7_ComputeSphereVisibility,
    dev7_GetTexture,             dev7_SetTexture,
    dev7_GetTextureStageState,   dev7_SetTextureStageState,
    dev7_ValidateDevice,         dev7_ApplyStateBlock,
    dev7_CaptureStateBlock,      dev7_DeleteStateBlock,
    dev7_CreateStateBlock,       dev7_Load,
    dev7_LightEnable,            dev7_GetLightEnable,
    dev7_SetClipPlane,           dev7_GetClipPlane,
    dev7_GetInfo};
