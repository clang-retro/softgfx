/* d3d.c - the IDirect3D2 interface of softgfx, the device descriptions
 * and the root softgl context.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The root softgl context. */
static sgl_context *gl_root;

/* Makes the root softgl context if necessary, and gives it. */
sgl_context *d3d_gl_root(void) {
  if (!gl_root)
    gl_root = sgl_create_context(NULL);
  return gl_root;
}

/* Gives the GL type for 0xAARRGGBB values with GL_BGRA. */
GLenum d3d_gl_argb_type(void) {
  static const uint32_t one = 1;
  return *(const uint8_t *)&one ? GL_UNSIGNED_BYTE : GL_UNSIGNED_INT_8_8_8_8_REV;
}

/* Fills the primitive capabilities of softgfx. */
static void prim_caps(D3DPRIMCAPS *p) {
  p->dwSize = sizeof(*p);
  p->dwMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW |
                  D3DPMISCCAPS_CULLCCW;
  p->dwRasterCaps = D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_SUBPIXEL | D3DPRASTERCAPS_FOGVERTEX |
                    D3DPRASTERCAPS_FOGTABLE;
  p->dwZCmpCaps = D3DPCMPCAPS_NEVER | D3DPCMPCAPS_LESS | D3DPCMPCAPS_EQUAL |
                  D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_GREATER | D3DPCMPCAPS_NOTEQUAL |
                  D3DPCMPCAPS_GREATEREQUAL | D3DPCMPCAPS_ALWAYS;
  p->dwAlphaCmpCaps = p->dwZCmpCaps;
  p->dwSrcBlendCaps = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR |
                      D3DPBLENDCAPS_INVSRCCOLOR | D3DPBLENDCAPS_SRCALPHA |
                      D3DPBLENDCAPS_INVSRCALPHA | D3DPBLENDCAPS_DESTALPHA |
                      D3DPBLENDCAPS_INVDESTALPHA | D3DPBLENDCAPS_DESTCOLOR |
                      D3DPBLENDCAPS_INVDESTCOLOR | D3DPBLENDCAPS_SRCALPHASAT |
                      D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA;
  p->dwDestBlendCaps = p->dwSrcBlendCaps;
  p->dwShadeCaps = D3DPSHADECAPS_COLORFLATRGB | D3DPSHADECAPS_COLORGOURAUDRGB |
                   D3DPSHADECAPS_SPECULARFLATRGB | D3DPSHADECAPS_SPECULARGOURAUDRGB |
                   D3DPSHADECAPS_ALPHAFLATBLEND | D3DPSHADECAPS_ALPHAGOURAUDBLEND |
                   D3DPSHADECAPS_FOGFLAT | D3DPSHADECAPS_FOGGOURAUD;
  p->dwTextureCaps = D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA |
                     D3DPTEXTURECAPS_TRANSPARENCY | D3DPTEXTURECAPS_BORDER;
  p->dwTextureFilterCaps = D3DPTFILTERCAPS_NEAREST | D3DPTFILTERCAPS_LINEAR |
                           D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR |
                           D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MAGFLINEAR;
  p->dwTextureBlendCaps = D3DPTBLENDCAPS_DECAL | D3DPTBLENDCAPS_MODULATE |
                          D3DPTBLENDCAPS_DECALALPHA | D3DPTBLENDCAPS_MODULATEALPHA |
                          D3DPTBLENDCAPS_COPY | D3DPTBLENDCAPS_ADD;
  p->dwTextureAddressCaps = D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_MIRROR |
                            D3DPTADDRESSCAPS_CLAMP | D3DPTADDRESSCAPS_BORDER |
                            D3DPTADDRESSCAPS_INDEPENDENTUV;
  p->dwStippleWidth = 0;
  p->dwStippleHeight = 0;
}

/* Fills the device description of softgfx. The HAL device and the RGB
 * device have the same capabilities. */
void d3d_device_desc(D3DDEVICEDESC *d, int hw) {
  (void)hw;
  memset(d, 0, sizeof(*d));
  d->dwSize = sizeof(*d);
  d->dwFlags = D3DDD_COLORMODEL | D3DDD_DEVCAPS | D3DDD_TRANSFORMCAPS | D3DDD_LIGHTINGCAPS |
               D3DDD_BCLIPPING | D3DDD_LINECAPS | D3DDD_TRICAPS | D3DDD_DEVICERENDERBITDEPTH |
               D3DDD_DEVICEZBUFFERBITDEPTH | D3DDD_MAXBUFFERSIZE | D3DDD_MAXVERTEXCOUNT;
  d->dcmColorModel = D3DCOLOR_RGB;
  d->dwDevCaps = D3DDEVCAPS_FLOATTLVERTEX | D3DDEVCAPS_EXECUTESYSTEMMEMORY |
                 D3DDEVCAPS_TLVERTEXSYSTEMMEMORY | D3DDEVCAPS_TEXTURESYSTEMMEMORY |
                 D3DDEVCAPS_DRAWPRIMTLVERTEX | D3DDEVCAPS_CANRENDERAFTERFLIP;
  d->dtcTransformCaps.dwSize = sizeof(d->dtcTransformCaps);
  d->dtcTransformCaps.dwCaps = D3DTRANSFORMCAPS_CLIP;
  d->bClipping = TRUE;
  d->dlcLightingCaps.dwSize = sizeof(d->dlcLightingCaps);
  d->dlcLightingCaps.dwCaps = D3DLIGHTCAPS_POINT | D3DLIGHTCAPS_SPOT | D3DLIGHTCAPS_DIRECTIONAL |
                              D3DLIGHTCAPS_PARALLELPOINT;
  d->dlcLightingCaps.dwLightingModel = D3DLIGHTINGMODEL_RGB;
  d->dlcLightingCaps.dwNumLights = D3D_MAX_LIGHTS;
  prim_caps(&d->dpcLineCaps);
  prim_caps(&d->dpcTriCaps);
  d->dwDeviceRenderBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
  d->dwDeviceZBufferBitDepth = DDBD_16 | DDBD_32;
  d->dwMaxBufferSize = 0;
  d->dwMaxVertexCount = 65535;
  d->dwMinTextureWidth = 1;
  d->dwMinTextureHeight = 1;
  d->dwMaxTextureWidth = D3D_MAX_TEX;
  d->dwMaxTextureHeight = D3D_MAX_TEX;
  /* DirectX 6. */
  d->dwMaxTextureRepeat = 32768;
  d->dwMaxTextureAspectRatio = D3D_MAX_TEX;
  d->dwMaxAnisotropy = 1;
  d->dwStencilCaps = D3DSTENCILCAPS_KEEP | D3DSTENCILCAPS_ZERO | D3DSTENCILCAPS_REPLACE |
                     D3DSTENCILCAPS_INCRSAT | D3DSTENCILCAPS_DECRSAT | D3DSTENCILCAPS_INVERT |
                     D3DSTENCILCAPS_INCR | D3DSTENCILCAPS_DECR;
  d->dwFVFCaps = D3D_GL_STAGES;
  d->dwTextureOpCaps =
      D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG1 | D3DTEXOPCAPS_SELECTARG2 |
      D3DTEXOPCAPS_MODULATE | D3DTEXOPCAPS_MODULATE2X | D3DTEXOPCAPS_MODULATE4X |
      D3DTEXOPCAPS_ADD | D3DTEXOPCAPS_ADDSIGNED | D3DTEXOPCAPS_ADDSIGNED2X |
      D3DTEXOPCAPS_SUBTRACT | D3DTEXOPCAPS_BLENDDIFFUSEALPHA | D3DTEXOPCAPS_BLENDTEXTUREALPHA |
      D3DTEXOPCAPS_BLENDFACTORALPHA | D3DTEXOPCAPS_BLENDCURRENTALPHA | D3DTEXOPCAPS_DOTPRODUCT3;
  d->wMaxTextureBlendStages = D3D_GL_STAGES;
  d->wMaxSimultaneousTextures = D3D_GL_STAGES;
}

/* Gives the object of an IDirect3D2 pointer. */
#define D3DOBJ(p) ((d3d_object *)(void *)(p))

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE d3d_QueryInterface(IDirect3D2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv);

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE d3d_AddRef(IDirect3D2 FAR *This) {
  return ++D3DOBJ(This)->ref;
}

/* Removes a reference. After the last one, frees the object and
 * removes its reference to DirectDraw. */
static ULONG STDMETHODCALLTYPE d3d_Release(IDirect3D2 FAR *This) {
  d3d_object *d = D3DOBJ(This);
  ULONG r = --d->ref;
  if (r)
    return r;
  d->dd->iface1.lpVtbl->Release(&d->dd->iface1);
  free(d);
  return 0;
}

/* Calls cb for the RGB device and for the HAL device. */
static HRESULT STDMETHODCALLTYPE d3d_EnumDevices(IDirect3D2 FAR *This, LPD3DENUMDEVICESCALLBACK cb,
                                                 LPVOID ctx) {
  D3DDEVICEDESC hw, sw;
  GUID g;
  (void)This;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  /* The RGB device: a software device, so its HAL description is
   * empty. */
  memset(&hw, 0, sizeof(hw));
  hw.dwSize = sizeof(hw);
  d3d_device_desc(&sw, 0);
  g = IID_IDirect3DRGBDevice;
  if (cb(&g, (LPSTR) "softgfx RGB emulation", (LPSTR) "RGB Emulation", &hw, &sw, ctx) ==
      DDENUMRET_CANCEL)
    return D3D_OK;
  d3d_device_desc(&hw, 1);
  d3d_device_desc(&sw, 1);
  g = IID_IDirect3DHALDevice;
  cb(&g, (LPSTR) "softgfx HAL", (LPSTR) "Direct3D HAL", &hw, &sw, ctx);
  return D3D_OK;
}

/* Makes a light. */
static HRESULT STDMETHODCALLTYPE d3d_CreateLight(IDirect3D2 FAR *This, LPDIRECT3DLIGHT FAR *out,
                                                 IUnknown FAR *outer) {
  (void)This;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return d3d_light_create(out);
}

/* Makes a material. */
static HRESULT STDMETHODCALLTYPE d3d_CreateMaterial(IDirect3D2 FAR *This,
                                                    LPDIRECT3DMATERIAL2 FAR *out,
                                                    IUnknown FAR *outer) {
  (void)This;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return d3d_material_create(out);
}

/* Makes a viewport. */
static HRESULT STDMETHODCALLTYPE d3d_CreateViewport(IDirect3D2 FAR *This,
                                                    LPDIRECT3DVIEWPORT2 FAR *out,
                                                    IUnknown FAR *outer) {
  (void)This;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return d3d_viewport_create(out);
}

/* Finds the device that agrees with a search. softgfx has the RGB
 * device and the HAL device. The mono color model is not supported. */
static HRESULT STDMETHODCALLTYPE d3d_FindDevice(IDirect3D2 FAR *This, LPD3DFINDDEVICESEARCH s,
                                                LPD3DFINDDEVICERESULT r) {
  int hw = 1;
  DWORD head = (DWORD)offsetof(D3DFINDDEVICERESULT, ddHwDesc), size;
  D3DDEVICEDESC d, none;
  BYTE *p;
  (void)This;
  if (!s || !r || r->dwSize < head)
    return DDERR_INVALIDPARAMS;
  /* The size of each description: DirectX 3, 5 or 6. */
  size = (r->dwSize - head) / 2;
  if (size != D3DDEVICEDESCSIZE_V1 && size != D3DDEVICEDESCSIZE_V2 && size < D3DDEVICEDESCSIZE)
    return DDERR_INVALIDPARAMS;
  if (size > D3DDEVICEDESCSIZE)
    size = D3DDEVICEDESCSIZE;
  if ((s->dwFlags & D3DFDS_COLORMODEL) && s->dcmColorModel != D3DCOLOR_RGB)
    return DDERR_NOTFOUND;
  if (s->dwFlags & D3DFDS_HARDWARE)
    hw = s->bHardware ? 1 : 0;
  if (s->dwFlags & D3DFDS_GUID) {
    if (d3d_guid_equal(&s->guid, &IID_IDirect3DHALDevice))
      hw = 1;
    else if (d3d_guid_equal(&s->guid, &IID_IDirect3DRGBDevice) ||
             d3d_guid_equal(&s->guid, &IID_IDirect3DMMXDevice) ||
             d3d_guid_equal(&s->guid, &IID_IDirect3DRefDevice))
      hw = 0;
    else
      return DDERR_NOTFOUND;
  }
  r->guid = hw ? IID_IDirect3DHALDevice : IID_IDirect3DRGBDevice;
  /* The two descriptions follow the GUID, each of the size size. */
  p = (BYTE *)r + head;
  d3d_device_desc(&d, 1);
  d.dwSize = size;
  memset(&none, 0, sizeof(none));
  none.dwSize = size;
  memcpy(p, hw ? &d : &none, size);
  memcpy(p + size, &d, size);
  return D3D_OK;
}

/* Makes a device that draws to a surface. */
static HRESULT STDMETHODCALLTYPE d3d_CreateDevice(IDirect3D2 FAR *This, REFCLSID guid,
                                                  LPDIRECTDRAWSURFACE surf,
                                                  LPDIRECT3DDEVICE2 FAR *out) {
  dd_surface *s = DD_SURF(surf);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!s)
    return DDERR_INVALIDPARAMS;
  return d3d_device_create(D3DOBJ(This), (const GUID *)guid, s, out);
}

const IDirect3D2Vtbl d3d_obj2_vtbl = {
    d3d_QueryInterface, d3d_AddRef,         d3d_Release,    d3d_EnumDevices, d3d_CreateLight,
    d3d_CreateMaterial, d3d_CreateViewport, d3d_FindDevice, d3d_CreateDevice};

/* Gives IUnknown, IDirect3D, IDirect3D2 and IDirect3D3. Gives the interfaces of DirectDraw for
 * their IIDs. */
static HRESULT STDMETHODCALLTYPE d3d_QueryInterface(IDirect3D2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  d3d_object *d = D3DOBJ(This);
  const GUID *g = (const GUID *)riid;
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(g, &iid_unknown) || d3d_guid_equal(g, &IID_IDirect3D2)) {
    d->ref++;
    *ppv = &d->iface;
    return D3D_OK;
  }
  if (d3d_guid_equal(g, &IID_IDirect3D)) {
    d->ref++;
    *ppv = &d->iface1;
    return D3D_OK;
  }
  if (d3d_guid_equal(g, &IID_IDirect3D3)) {
    d->ref++;
    *ppv = &d->iface3;
    return D3D_OK;
  }
  if (d3d_guid_equal(g, &IID_IDirect3D7)) {
    d->ref++;
    *ppv = &d->iface7;
    return D3D_OK;
  }
  return d->dd->iface1.lpVtbl->QueryInterface(&d->dd->iface1, riid, ppv);
}

/* The methods of IDirect3D (DirectX 3). They call the methods of
 * IDirect3D2. */

/* Gives the object of an IDirect3D pointer. */
#define D3DOBJ1(p) ((d3d_object *)(void *)((char *)(p)-offsetof(d3d_object, iface1)))

/* Gives an interface of the object (the version 1 interface). */
static HRESULT STDMETHODCALLTYPE d3d1_QueryInterface(IDirect3D FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_QueryInterface(&D3DOBJ1(This)->iface, riid, ppv);
}

/* Adds a reference to the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE d3d1_AddRef(IDirect3D FAR *This) {
  return d3d_AddRef(&D3DOBJ1(This)->iface);
}

/* Removes a reference from the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE d3d1_Release(IDirect3D FAR *This) {
  return d3d_Release(&D3DOBJ1(This)->iface);
}

/* The object is ready when it is made. */
static HRESULT STDMETHODCALLTYPE d3d1_Initialize(IDirect3D FAR *This, REFIID riid) {
  (void)This;
  (void)riid;
  return DDERR_ALREADYINITIALIZED;
}

/* IDirect3D::EnumDevices. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE d3d1_EnumDevices(IDirect3D FAR *This, LPD3DENUMDEVICESCALLBACK cb,
                                                  LPVOID ctx) {
  return d3d_EnumDevices(&D3DOBJ1(This)->iface, cb, ctx);
}

/* IDirect3D::CreateLight. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE d3d1_CreateLight(IDirect3D FAR *This, LPDIRECT3DLIGHT FAR *out,
                                                  IUnknown FAR *outer) {
  return d3d_CreateLight(&D3DOBJ1(This)->iface, out, outer);
}

/* Makes a material and gives its IDirect3DMaterial interface. */
static HRESULT STDMETHODCALLTYPE d3d1_CreateMaterial(IDirect3D FAR *This,
                                                     LPDIRECT3DMATERIAL FAR *out,
                                                     IUnknown FAR *outer) {
  LPDIRECT3DMATERIAL2 m;
  HRESULT hr;
  (void)This;
  if (!out)
    return DDERR_INVALIDPARAMS;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  hr = d3d_material_create(&m);
  if (FAILED(hr))
    return hr;
  *out = &((d3d_material *)(void *)m)->iface1;
  return D3D_OK;
}

/* Makes a viewport and gives its IDirect3DViewport interface. */
static HRESULT STDMETHODCALLTYPE d3d1_CreateViewport(IDirect3D FAR *This,
                                                     LPDIRECT3DVIEWPORT FAR *out,
                                                     IUnknown FAR *outer) {
  LPDIRECT3DVIEWPORT2 v;
  HRESULT hr;
  (void)This;
  if (!out)
    return DDERR_INVALIDPARAMS;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  hr = d3d_viewport_create(&v);
  if (FAILED(hr))
    return hr;
  *out = &((d3d_viewport *)(void *)v)->iface1;
  return D3D_OK;
}

/* IDirect3D::FindDevice. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE d3d1_FindDevice(IDirect3D FAR *This, LPD3DFINDDEVICESEARCH s,
                                                 LPD3DFINDDEVICERESULT r) {
  return d3d_FindDevice(&D3DOBJ1(This)->iface, s, r);
}

static const IDirect3DVtbl d3d1_vtbl = {
    d3d1_QueryInterface, d3d1_AddRef,          d3d1_Release,
    d3d1_Initialize,     d3d1_EnumDevices,     d3d1_CreateLight,
    d3d1_CreateMaterial, d3d1_CreateViewport,  d3d1_FindDevice};

/* Gives 1 when guid is the IID of a device type. */
int d3d_is_device_guid(const GUID *guid) {
  return d3d_guid_equal(guid, &IID_IDirect3DRGBDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DHALDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DMMXDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DRefDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DNullDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DTnLHalDevice) ||
         d3d_guid_equal(guid, &IID_IDirect3DRampDevice);
}

/* Makes a device for the surface s and gives IDirect3DDevice. */
HRESULT d3d_device_query(dd_surface *s, const GUID *guid, void **ppv) {
  IDirect3D2 FAR *d3d;
  LPDIRECT3DDEVICE2 dev;
  HRESULT hr;
  if (!s->dd)
    return D3DERR_INVALID_DEVICE;
  hr = d3d_create(s->dd, 2, (void **)&d3d);
  if (FAILED(hr))
    return hr;
  hr = d3d_device_create(D3DOBJ(d3d), guid, s, &dev);
  /* The device keeps its own reference to the Direct3D object. */
  d3d_Release(d3d);
  if (FAILED(hr))
    return hr;
  *ppv = &((d3d_device *)(void *)dev)->iface1;
  return D3D_OK;
}

/* Makes the Direct3D object of dd. Gives the interface of the version
 * ver (1, 2 or 3). */
HRESULT d3d_create(dd_object *dd, int ver, void **ppv) {
  d3d_object *d = (d3d_object *)calloc(1, sizeof(*d));
  if (!d)
    return E_OUTOFMEMORY;
  d->iface.lpVtbl = (void *)&d3d_obj2_vtbl; /* const in some headers only */
  d->iface3.lpVtbl = (void *)&d3d_obj3_vtbl;
  d->iface7.lpVtbl = (void *)&d3d_obj7_vtbl;
  d->iface1.lpVtbl = (void *)&d3d1_vtbl; /* const in some headers only */
  d->ref = 1;
  d->dd = dd;
  dd->iface1.lpVtbl->AddRef(&dd->iface1);
  if (ver == 1)
    *ppv = &d->iface1;
  else if (ver == 3)
    *ppv = &d->iface3;
  else if (ver == 7)
    *ppv = &d->iface7;
  else
    *ppv = &d->iface;
  return D3D_OK;
}
