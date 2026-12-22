/* d3d8.c - Direct3DCreate8, the IDirect3D8 interface and the interface
 * IDs of Direct3D 8.
 *
 * softgfx has one adapter: the display of the platform, with the
 * software renderer. The HAL and the reference device types draw with
 * the same renderer.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../../include/sgfx_win.h"
#include "../sgfx_guid.h"

#undef DEFINE_GUID
#ifdef __cplusplus
#define SGFX_GUID_EXTERN extern "C"
#else
#define SGFX_GUID_EXTERN
#endif
/* Defines a GUID in this file. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  SGFX_GUID_EXTERN SGFX_GUID_WEAK const GUID FAR name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

/* The first include of d3d8.h, so its GUIDs are definitions here. */
#include "d3d8_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The device identifier of the softgfx adapter. */
static const GUID adapter_guid = {0x5F0D9E21, 0x8C3B, 0x4E7A,
                                  {0x9A, 0x61, 0x2B, 0x7C, 0x4D, 0x11, 0xE0, 0x38}};

/* Gives 1 when the two GUIDs are equal. */
static int guid_eq(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* The Direct3D 8 object. */
typedef struct d3d8_object {
  const IDirect3D8Vtbl *lpVtbl;
  ULONG ref;
} d3d8_object;

#define OBJ(p) ((d3d8_object *)(void *)(p))

/* Gives 1 for a device type of softgfx. */
static int dev_type_ok(D3DDEVTYPE t) {
  return t == D3DDEVTYPE_HAL || t == D3DDEVTYPE_REF;
}

/* Gives the object for IUnknown and IDirect3D8. */
static HRESULT STDMETHODCALLTYPE d3d8_QueryInterface(IDirect3D8 *This, REFIID riid, void **ppv) {
  if (!ppv)
    return E_POINTER;
  if (guid_eq((const GUID *)riid, &iid_unknown) || guid_eq((const GUID *)riid, &IID_IDirect3D8)) {
    OBJ(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE d3d8_AddRef(IDirect3D8 *This) {
  return ++OBJ(This)->ref;
}

/* Removes a reference and frees the object after the last one. */
static ULONG STDMETHODCALLTYPE d3d8_Release(IDirect3D8 *This) {
  ULONG r = --OBJ(This)->ref;
  if (!r)
    free(OBJ(This));
  return r;
}

/* softgfx has no pluggable software devices. */
static HRESULT STDMETHODCALLTYPE d3d8_RegisterSoftwareDevice(IDirect3D8 *This, void *init) {
  (void)This;
  (void)init;
  return D3DERR_INVALIDCALL;
}

/* softgfx has one adapter. */
static UINT STDMETHODCALLTYPE d3d8_GetAdapterCount(IDirect3D8 *This) {
  (void)This;
  return 1;
}

/* Describes the adapter. */
static HRESULT STDMETHODCALLTYPE d3d8_GetAdapterIdentifier(IDirect3D8 *This, UINT adapter,
                                                           DWORD flags,
                                                           D3DADAPTER_IDENTIFIER8 *id) {
  (void)This;
  (void)flags;
  if (adapter || !id)
    return D3DERR_INVALIDCALL;
  memset(id, 0, sizeof(*id));
  strcpy(id->Driver, "softgfx");
  strcpy(id->Description, "softgfx software renderer");
  id->DriverVersion.QuadPart = 0x0008000000010000LL;
  id->DeviceIdentifier = adapter_guid;
  id->WHQLLevel = 0;
  return D3D_OK;
}

/* Gives the number of display modes. Direct3D 8 enumerates all the
 * modes; softgfx gives the modes of X8R8G8B8 and then of R5G6B5. */
static UINT STDMETHODCALLTYPE d3d8_GetAdapterModeCount(IDirect3D8 *This, UINT adapter) {
  (void)This;
  if (adapter)
    return 0;
  return d3dc_mode_count(D3DFMT_X8R8G8B8) + d3dc_mode_count(D3DFMT_R5G6B5);
}

/* Gives a display mode. */
static HRESULT STDMETHODCALLTYPE d3d8_EnumAdapterModes(IDirect3D8 *This, UINT adapter, UINT mode,
                                                       D3DDISPLAYMODE *m) {
  UINT n32 = d3dc_mode_count(D3DFMT_X8R8G8B8);
  D3DFORMAT f = mode < n32 ? D3DFMT_X8R8G8B8 : D3DFMT_R5G6B5;
  (void)This;
  if (adapter || !m)
    return D3DERR_INVALIDCALL;
  if (!d3dc_mode(f, mode < n32 ? mode : mode - n32, &m->Width, &m->Height, &m->RefreshRate))
    return D3DERR_INVALIDCALL;
  m->Format = f;
  return D3D_OK;
}

/* Gives the current display mode. */
static HRESULT STDMETHODCALLTYPE d3d8_GetAdapterDisplayMode(IDirect3D8 *This, UINT adapter,
                                                           D3DDISPLAYMODE *m) {
  uint32_t f;
  (void)This;
  if (adapter || !m)
    return D3DERR_INVALIDCALL;
  d3dc_display_mode(&m->Width, &m->Height, &m->RefreshRate, &f);
  m->Format = (D3DFORMAT)f;
  return D3D_OK;
}

/* Tells if a device can use the display format and the back buffer
 * format. */
static HRESULT STDMETHODCALLTYPE d3d8_CheckDeviceType(IDirect3D8 *This, UINT adapter,
                                                     D3DDEVTYPE type, D3DFORMAT display,
                                                     D3DFORMAT back, BOOL windowed) {
  (void)This;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  if (!d3dc_format_ok(display, D3DC_USE_DISPLAY) || !d3dc_format_ok(back, D3DC_USE_BACKBUFFER))
    return D3DERR_NOTAVAILABLE;
  (void)windowed;
  return D3D_OK;
}

/* Tells if a device can use a format for a resource type and usage. */
static HRESULT STDMETHODCALLTYPE d3d8_CheckDeviceFormat(IDirect3D8 *This, UINT adapter,
                                                       D3DDEVTYPE type, D3DFORMAT adapter_fmt,
                                                       DWORD usage, D3DRESOURCETYPE rtype,
                                                       D3DFORMAT fmt) {
  int use;
  (void)This;
  (void)adapter_fmt;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  switch (rtype) {
  case D3DRTYPE_TEXTURE:
    use = D3DC_USE_TEXTURE;
    break;
  case D3DRTYPE_CUBETEXTURE:
    use = D3DC_USE_CUBE;
    break;
  case D3DRTYPE_VOLUMETEXTURE:
  case D3DRTYPE_VOLUME:
    use = D3DC_USE_VOLUME;
    break;
  case D3DRTYPE_SURFACE:
    use = D3DC_USE_TEXTURE;
    break;
  case D3DRTYPE_VERTEXBUFFER:
    return fmt == D3DFMT_VERTEXDATA ? D3D_OK : D3DERR_NOTAVAILABLE;
  case D3DRTYPE_INDEXBUFFER:
    return fmt == D3DFMT_INDEX16 || fmt == D3DFMT_INDEX32 ? D3D_OK : D3DERR_NOTAVAILABLE;
  default:
    return D3DERR_INVALIDCALL;
  }
  if (usage & D3DUSAGE_DEPTHSTENCIL)
    use = D3DC_USE_DEPTH;
  if ((usage & D3DUSAGE_RENDERTARGET) && !d3dc_format_ok(fmt, D3DC_USE_RENDERTARGET))
    return D3DERR_NOTAVAILABLE;
  if ((usage & D3DUSAGE_RENDERTARGET) && rtype == D3DRTYPE_VOLUMETEXTURE)
    return D3DERR_NOTAVAILABLE;
  return d3dc_format_ok(fmt, use) ? D3D_OK : D3DERR_NOTAVAILABLE;
}

/* softgfx has no multisampling. */
static HRESULT STDMETHODCALLTYPE d3d8_CheckDeviceMultiSampleType(IDirect3D8 *This, UINT adapter,
                                                                D3DDEVTYPE type, D3DFORMAT fmt,
                                                                BOOL windowed,
                                                                D3DMULTISAMPLE_TYPE ms) {
  (void)This;
  (void)fmt;
  (void)windowed;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  return ms == D3DMULTISAMPLE_NONE ? D3D_OK : D3DERR_NOTAVAILABLE;
}

/* Tells if a depth stencil format can be used with a render target
 * format: softgfx can use all the pairs. */
static HRESULT STDMETHODCALLTYPE d3d8_CheckDepthStencilMatch(IDirect3D8 *This, UINT adapter,
                                                            D3DDEVTYPE type,
                                                            D3DFORMAT adapter_fmt,
                                                            D3DFORMAT rt, D3DFORMAT ds) {
  (void)This;
  (void)adapter_fmt;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  if (!d3dc_format_ok(rt, D3DC_USE_RENDERTARGET) || !d3dc_format_ok(ds, D3DC_USE_DEPTH))
    return D3DERR_NOTAVAILABLE;
  return D3D_OK;
}

/* Gives the capabilities of a device type. */
static HRESULT STDMETHODCALLTYPE d3d8_GetDeviceCaps(IDirect3D8 *This, UINT adapter,
                                                   D3DDEVTYPE type, D3DCAPS8 *caps) {
  (void)This;
  if (adapter || !caps || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  d3d8_caps(caps, type);
  return D3D_OK;
}

/* softgfx has no monitor handles. */
static HMONITOR STDMETHODCALLTYPE d3d8_GetAdapterMonitor(IDirect3D8 *This, UINT adapter) {
  (void)This;
  (void)adapter;
  return NULL;
}

/* Makes a device. */
static HRESULT STDMETHODCALLTYPE d3d8_CreateDevice(IDirect3D8 *This, UINT adapter,
                                                  D3DDEVTYPE type, HWND focus, DWORD flags,
                                                  D3DPRESENT_PARAMETERS *pp,
                                                  IDirect3DDevice8 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (adapter || !pp || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  return d3d8_device_create(This, type, focus, flags, pp, out);
}

static const IDirect3D8Vtbl d3d8_vtbl = {
    d3d8_QueryInterface,        d3d8_AddRef,
    d3d8_Release,               d3d8_RegisterSoftwareDevice,
    d3d8_GetAdapterCount,       d3d8_GetAdapterIdentifier,
    d3d8_GetAdapterModeCount,   d3d8_EnumAdapterModes,
    d3d8_GetAdapterDisplayMode, d3d8_CheckDeviceType,
    d3d8_CheckDeviceFormat,     d3d8_CheckDeviceMultiSampleType,
    d3d8_CheckDepthStencilMatch, d3d8_GetDeviceCaps,
    d3d8_GetAdapterMonitor,     d3d8_CreateDevice};

/* Makes the Direct3D 8 object. */
IDirect3D8 *WINAPI Direct3DCreate8(UINT sdk) {
  d3d8_object *o;
  if (sdk != D3D_SDK_VERSION)
    return NULL;
  o = (d3d8_object *)calloc(1, sizeof(*o));
  if (!o)
    return NULL;
  o->lpVtbl = &d3d8_vtbl;
  o->ref = 1;
  return (IDirect3D8 *)(void *)o;
}

/* Fills the capabilities of softgfx. */
void d3d8_caps(D3DCAPS8 *c, D3DDEVTYPE type) {
  DWORD cmp = D3DPCMPCAPS_NEVER | D3DPCMPCAPS_LESS | D3DPCMPCAPS_EQUAL | D3DPCMPCAPS_LESSEQUAL |
              D3DPCMPCAPS_GREATER | D3DPCMPCAPS_NOTEQUAL | D3DPCMPCAPS_GREATEREQUAL |
              D3DPCMPCAPS_ALWAYS;
  DWORD blend = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR |
                D3DPBLENDCAPS_INVSRCCOLOR | D3DPBLENDCAPS_SRCALPHA | D3DPBLENDCAPS_INVSRCALPHA |
                D3DPBLENDCAPS_DESTALPHA | D3DPBLENDCAPS_INVDESTALPHA | D3DPBLENDCAPS_DESTCOLOR |
                D3DPBLENDCAPS_INVDESTCOLOR | D3DPBLENDCAPS_SRCALPHASAT |
                D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA;
  DWORD filter = D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR |
                 D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR |
                 D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MAGFLINEAR;
  DWORD address = D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_MIRROR | D3DPTADDRESSCAPS_CLAMP |
                  D3DPTADDRESSCAPS_BORDER | D3DPTADDRESSCAPS_INDEPENDENTUV |
                  D3DPTADDRESSCAPS_MIRRORONCE;
  memset(c, 0, sizeof(*c));
  c->DeviceType = type;
  c->AdapterOrdinal = 0;
  c->Caps2 = D3DCAPS2_CANRENDERWINDOWED | D3DCAPS2_DYNAMICTEXTURES | D3DCAPS2_FULLSCREENGAMMA;
  c->PresentationIntervals = D3DPRESENT_INTERVAL_IMMEDIATE | D3DPRESENT_INTERVAL_ONE;
  c->DevCaps = D3DDEVCAPS_EXECUTESYSTEMMEMORY | D3DDEVCAPS_TLVERTEXSYSTEMMEMORY |
               D3DDEVCAPS_TEXTURESYSTEMMEMORY | D3DDEVCAPS_DRAWPRIMTLVERTEX |
               D3DDEVCAPS_CANRENDERAFTERFLIP | D3DDEVCAPS_DRAWPRIMITIVES2 |
               D3DDEVCAPS_DRAWPRIMITIVES2EX | D3DDEVCAPS_HWTRANSFORMANDLIGHT |
               D3DDEVCAPS_HWRASTERIZATION | D3DDEVCAPS_PUREDEVICE;
  c->PrimitiveMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW |
                         D3DPMISCCAPS_CULLCCW | D3DPMISCCAPS_COLORWRITEENABLE |
                         D3DPMISCCAPS_BLENDOP | D3DPMISCCAPS_CLIPTLVERTS;
  c->RasterCaps = D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_FOGVERTEX | D3DPRASTERCAPS_FOGTABLE |
                  D3DPRASTERCAPS_MIPMAPLODBIAS | D3DPRASTERCAPS_ZBIAS | D3DPRASTERCAPS_ZFOG |
                  D3DPRASTERCAPS_COLORPERSPECTIVE;
  c->ZCmpCaps = cmp;
  c->AlphaCmpCaps = cmp;
  c->SrcBlendCaps = blend;
  c->DestBlendCaps = blend;
  c->ShadeCaps = D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_SPECULARGOURAUDRGB |
                 D3DPSHADECAPS_ALPHAGOURAUDBLEND | D3DPSHADECAPS_FOGGOURAUD;
  c->TextureCaps = D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA |
                   D3DPTEXTURECAPS_ALPHAPALETTE | D3DPTEXTURECAPS_PROJECTED |
                   D3DPTEXTURECAPS_CUBEMAP | D3DPTEXTURECAPS_VOLUMEMAP | D3DPTEXTURECAPS_MIPMAP |
                   D3DPTEXTURECAPS_MIPVOLUMEMAP | D3DPTEXTURECAPS_MIPCUBEMAP;
  c->TextureFilterCaps = filter;
  c->CubeTextureFilterCaps = filter;
  c->VolumeTextureFilterCaps = filter;
  c->TextureAddressCaps = address;
  c->VolumeTextureAddressCaps = address;
  c->LineCaps = D3DLINECAPS_TEXTURE | D3DLINECAPS_ZTEST | D3DLINECAPS_BLEND |
                D3DLINECAPS_ALPHACMP | D3DLINECAPS_FOG;
  c->MaxTextureWidth = D3DC_MAX_TEXTURE;
  c->MaxTextureHeight = D3DC_MAX_TEXTURE;
  c->MaxVolumeExtent = D3DC_MAX_VOLUME;
  c->MaxTextureRepeat = 8192;
  c->MaxTextureAspectRatio = D3DC_MAX_TEXTURE;
  c->MaxAnisotropy = 1;
  c->MaxVertexW = 1e10f;
  c->GuardBandLeft = -32768.0f;
  c->GuardBandTop = -32768.0f;
  c->GuardBandRight = 32767.0f;
  c->GuardBandBottom = 32767.0f;
  c->StencilCaps = D3DSTENCILCAPS_KEEP | D3DSTENCILCAPS_ZERO | D3DSTENCILCAPS_REPLACE |
                   D3DSTENCILCAPS_INCRSAT | D3DSTENCILCAPS_DECRSAT | D3DSTENCILCAPS_INVERT |
                   D3DSTENCILCAPS_INCR | D3DSTENCILCAPS_DECR;
  c->FVFCaps = 8 | D3DFVFCAPS_DONOTSTRIPELEMENTS;
  c->TextureOpCaps =
      D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG1 | D3DTEXOPCAPS_SELECTARG2 |
      D3DTEXOPCAPS_MODULATE | D3DTEXOPCAPS_MODULATE2X | D3DTEXOPCAPS_MODULATE4X |
      D3DTEXOPCAPS_ADD | D3DTEXOPCAPS_ADDSIGNED | D3DTEXOPCAPS_ADDSIGNED2X |
      D3DTEXOPCAPS_SUBTRACT | D3DTEXOPCAPS_ADDSMOOTH | D3DTEXOPCAPS_BLENDDIFFUSEALPHA |
      D3DTEXOPCAPS_BLENDTEXTUREALPHA | D3DTEXOPCAPS_BLENDFACTORALPHA |
      D3DTEXOPCAPS_BLENDTEXTUREALPHAPM | D3DTEXOPCAPS_BLENDCURRENTALPHA |
      D3DTEXOPCAPS_PREMODULATE | D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR |
      D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA | D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR |
      D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA | D3DTEXOPCAPS_DOTPRODUCT3 |
      D3DTEXOPCAPS_MULTIPLYADD | D3DTEXOPCAPS_LERP;
  c->MaxTextureBlendStages = D3DC_GL_STAGES;
  c->MaxSimultaneousTextures = D3DC_GL_STAGES;
  c->VertexProcessingCaps = D3DVTXPCAPS_TEXGEN | D3DVTXPCAPS_MATERIALSOURCE7 |
                            D3DVTXPCAPS_DIRECTIONALLIGHTS | D3DVTXPCAPS_POSITIONALLIGHTS |
                            D3DVTXPCAPS_LOCALVIEWER;
  c->MaxActiveLights = D3DC_MAX_LIGHTS;
  c->MaxUserClipPlanes = D3DC_MAX_CLIP;
  c->MaxVertexBlendMatrices = 4;
  c->MaxVertexBlendMatrixIndex = 0;
  c->MaxPointSize = 64.0f;
  c->MaxPrimitiveCount = 0xFFFFF;
  c->MaxVertexIndex = 0xFFFFFF;
  c->MaxStreams = D3DC_STREAMS;
  c->MaxStreamStride = 255;
  c->VertexShaderVersion = D3DVS_VERSION(1, 1);
  c->MaxVertexShaderConst = D3D8_VS_CONSTS;
  c->PixelShaderVersion = D3DPS_VERSION(1, 4);
  c->MaxPixelShaderValue = 8.0f;
}

/* Fills the presentation parameters of the core. */
int d3d8_present_params(d3dc_present *out, const D3DPRESENT_PARAMETERS *pp) {
  if (!pp || pp->BackBufferCount > D3DPRESENT_BACK_BUFFERS_MAX ||
      pp->SwapEffect < D3DSWAPEFFECT_DISCARD || pp->SwapEffect > D3DSWAPEFFECT_COPY_VSYNC ||
      (pp->MultiSampleType != D3DMULTISAMPLE_NONE && pp->SwapEffect != D3DSWAPEFFECT_DISCARD))
    return 0;
  memset(out, 0, sizeof(*out));
  out->width = pp->BackBufferWidth;
  out->height = pp->BackBufferHeight;
  out->format = pp->BackBufferFormat;
  out->count = pp->BackBufferCount ? pp->BackBufferCount : 1;
  out->swap_effect = pp->SwapEffect;
  out->hwnd = pp->hDeviceWindow;
  out->windowed = pp->Windowed;
  out->auto_ds = pp->EnableAutoDepthStencil;
  out->ds_format = pp->AutoDepthStencilFormat;
  out->flags = pp->Flags;
  out->interval = pp->FullScreen_PresentationInterval;
  if (out->windowed && out->format == D3DFMT_UNKNOWN) {
    UINT w, h, r;
    uint32_t f;
    d3dc_display_mode(&w, &h, &r, &f);
    out->format = f;
  }
  return 1;
}
