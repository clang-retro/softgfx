/* d3d9.c - Direct3DCreate9, Direct3DCreate9Ex, the IDirect3D9 and
 * IDirect3D9Ex interfaces and the interface IDs of Direct3D 9.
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

/* The first include of d3d9.h, so its GUIDs are definitions here. */
#include "d3d9_int.h"

D3D9_METHODS_BEGIN

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The device identifier of the softgfx adapter (the same adapter as
 * Direct3D 8). */
static const GUID adapter_guid = {0x5F0D9E21, 0x8C3B, 0x4E7A,
                                  {0x9A, 0x61, 0x2B, 0x7C, 0x4D, 0x11, 0xE0, 0x38}};

/* Gives 1 when the two GUIDs are equal. */
static int guid_eq(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* The Direct3D 9 object. ex is 1 for an object of Direct3DCreate9Ex. */
typedef struct d3d9_object {
  const IDirect3D9ExVtbl *lpVtbl;
  ULONG ref;
  int ex;
} d3d9_object;

#define OBJ(p) ((d3d9_object *)(void *)(p))

/* Gives 1 for a device type of softgfx. */
static int dev_type_ok(D3DDEVTYPE t) {
  return t == D3DDEVTYPE_HAL || t == D3DDEVTYPE_REF;
}

/* The formats of the display modes, in the order of the enumeration. */
static int mode_format_ok(D3DFORMAT f) {
  return f == D3DFMT_X8R8G8B8 || f == D3DFMT_R5G6B5;
}

/* Gives the object for IUnknown, IDirect3D9 and (9Ex only)
 * IDirect3D9Ex. */
static HRESULT STDMETHODCALLTYPE d3d9_QueryInterface(IDirect3D9Ex *This, REFIID riid, void **ppv) {
  if (!ppv)
    return E_POINTER;
  if (guid_eq((const GUID *)riid, &iid_unknown) || guid_eq((const GUID *)riid, &IID_IDirect3D9) ||
      (OBJ(This)->ex && guid_eq((const GUID *)riid, &IID_IDirect3D9Ex))) {
    OBJ(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE d3d9_AddRef(IDirect3D9Ex *This) {
  return ++OBJ(This)->ref;
}

/* Removes a reference and frees the object after the last one. */
static ULONG STDMETHODCALLTYPE d3d9_Release(IDirect3D9Ex *This) {
  ULONG r = --OBJ(This)->ref;
  if (!r)
    free(OBJ(This));
  return r;
}

/* softgfx has no pluggable software devices. */
static HRESULT STDMETHODCALLTYPE d3d9_RegisterSoftwareDevice(IDirect3D9Ex *This, void *init) {
  (void)This;
  (void)init;
  return D3DERR_INVALIDCALL;
}

/* softgfx has one adapter. */
static UINT STDMETHODCALLTYPE d3d9_GetAdapterCount(IDirect3D9Ex *This) {
  (void)This;
  return 1;
}

/* Describes the adapter. */
static HRESULT STDMETHODCALLTYPE d3d9_GetAdapterIdentifier(IDirect3D9Ex *This, UINT adapter,
                                                           DWORD flags,
                                                           D3DADAPTER_IDENTIFIER9 *id) {
  (void)This;
  (void)flags;
  if (adapter || !id)
    return D3DERR_INVALIDCALL;
  memset(id, 0, sizeof(*id));
  strcpy(id->Driver, "softgfx");
  strcpy(id->Description, "softgfx software renderer");
  strcpy(id->DeviceName, "\\\\.\\DISPLAY1");
  id->DriverVersion.QuadPart = 0x0009000000010000LL;
  id->DeviceIdentifier = adapter_guid;
  id->WHQLLevel = 0;
  return D3D_OK;
}

/* Gives the number of display modes of a format. */
static UINT STDMETHODCALLTYPE d3d9_GetAdapterModeCount(IDirect3D9Ex *This, UINT adapter,
                                                       D3DFORMAT f) {
  (void)This;
  return adapter || !mode_format_ok(f) ? 0 : d3dc_mode_count(f);
}

/* Gives a display mode of a format. */
static HRESULT STDMETHODCALLTYPE d3d9_EnumAdapterModes(IDirect3D9Ex *This, UINT adapter,
                                                       D3DFORMAT f, UINT mode,
                                                       D3DDISPLAYMODE *m) {
  (void)This;
  if (adapter || !m || !mode_format_ok(f))
    return D3DERR_INVALIDCALL;
  if (!d3dc_mode(f, mode, &m->Width, &m->Height, &m->RefreshRate))
    return D3DERR_INVALIDCALL;
  m->Format = f;
  return D3D_OK;
}

/* Gives the current display mode. */
static HRESULT STDMETHODCALLTYPE d3d9_GetAdapterDisplayMode(IDirect3D9Ex *This, UINT adapter,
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
static HRESULT STDMETHODCALLTYPE d3d9_CheckDeviceType(IDirect3D9Ex *This, UINT adapter,
                                                     D3DDEVTYPE type, D3DFORMAT display,
                                                     D3DFORMAT back, BOOL windowed) {
  (void)This;
  (void)windowed;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  if (!d3dc_format_ok(display, D3DC_USE_DISPLAY) ||
      (back != D3DFMT_UNKNOWN && !d3dc_format_ok(back, D3DC_USE_BACKBUFFER)))
    return D3DERR_NOTAVAILABLE;
  return D3D_OK;
}

/* Tells if a device can use a format for a resource type and usage. */
/* Gives 1 when the format fmt accepts the sRGB queries of usage. A
 * texture reads sRGB with 8 bits for each channel or with DXT; a render
 * target writes sRGB with 8 bits for each channel. */
static int srgb_ok(D3DFORMAT fmt, DWORD usage) {
  int rgb8 = fmt == D3DFMT_A8R8G8B8 || fmt == D3DFMT_X8R8G8B8;
  if ((usage & D3DUSAGE_QUERY_SRGBWRITE) && !rgb8)
    return 0;
  return rgb8 || d3dc_format_dxt(fmt);
}

static HRESULT STDMETHODCALLTYPE d3d9_CheckDeviceFormat(IDirect3D9Ex *This, UINT adapter,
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
  case D3DRTYPE_SURFACE:
    use = D3DC_USE_TEXTURE;
    break;
  case D3DRTYPE_CUBETEXTURE:
    use = D3DC_USE_CUBE;
    break;
  case D3DRTYPE_VOLUMETEXTURE:
  case D3DRTYPE_VOLUME:
    use = D3DC_USE_VOLUME;
    break;
  case D3DRTYPE_VERTEXBUFFER:
    return fmt == D3DFMT_VERTEXDATA ? D3D_OK : D3DERR_NOTAVAILABLE;
  case D3DRTYPE_INDEXBUFFER:
    return fmt == D3DFMT_INDEX16 || fmt == D3DFMT_INDEX32 ? D3D_OK : D3DERR_NOTAVAILABLE;
  default:
    return D3DERR_INVALIDCALL;
  }
  /* The sRGB reads and writes need 8 bits for each channel. softgfx
   * has no vertex textures and no displacement maps. */
  if ((usage & (D3DUSAGE_QUERY_SRGBREAD | D3DUSAGE_QUERY_SRGBWRITE)) && !srgb_ok(fmt, usage))
    return D3DERR_NOTAVAILABLE;
  if (usage & (D3DUSAGE_QUERY_VERTEXTEXTURE | D3DUSAGE_DMAP))
    return D3DERR_NOTAVAILABLE;
  if (usage & D3DUSAGE_DEPTHSTENCIL)
    use = D3DC_USE_DEPTH;
  if (usage & D3DUSAGE_RENDERTARGET) {
    if (!d3dc_format_ok(fmt, D3DC_USE_RENDERTARGET) || rtype == D3DRTYPE_VOLUMETEXTURE)
      return D3DERR_NOTAVAILABLE;
  }
  if (!d3dc_format_ok(fmt, use))
    return D3DERR_NOTAVAILABLE;
  /* The automatic mipmaps use StretchRect, which cannot read the
   * compressed formats. */
  if ((usage & D3DUSAGE_AUTOGENMIPMAP) && d3dc_format_dxt(fmt))
    return D3DOK_NOAUTOGEN;
  return D3D_OK;
}

/* softgfx has no multisampling: one quality level of no
 * multisampling. */
static HRESULT STDMETHODCALLTYPE d3d9_CheckDeviceMultiSampleType(IDirect3D9Ex *This, UINT adapter,
                                                                D3DDEVTYPE type, D3DFORMAT fmt,
                                                                BOOL windowed,
                                                                D3DMULTISAMPLE_TYPE ms,
                                                                DWORD *quality) {
  (void)This;
  (void)fmt;
  (void)windowed;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  if (ms != D3DMULTISAMPLE_NONE)
    return D3DERR_NOTAVAILABLE;
  if (quality)
    *quality = 1;
  return D3D_OK;
}

/* Tells if a depth stencil format can be used with a render target
 * format: softgfx can use all the pairs. */
static HRESULT STDMETHODCALLTYPE d3d9_CheckDepthStencilMatch(IDirect3D9Ex *This, UINT adapter,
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

/* Tells if StretchRect can change the format src to dst: softgfx
 * converts between all the formats that are not compressed and not
 * depth formats. */
static HRESULT STDMETHODCALLTYPE d3d9_CheckDeviceFormatConversion(IDirect3D9Ex *This,
                                                                 UINT adapter, D3DDEVTYPE type,
                                                                 D3DFORMAT src, D3DFORMAT dst) {
  (void)This;
  if (adapter || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  if (!d3dc_format_ok(src, D3DC_USE_TEXTURE) || d3dc_format_dxt(src) ||
      !d3dc_format_ok(dst, D3DC_USE_RENDERTARGET))
    return D3DERR_NOTAVAILABLE;
  return D3D_OK;
}

/* Gives the capabilities of a device type. */
static HRESULT STDMETHODCALLTYPE d3d9_GetDeviceCaps(IDirect3D9Ex *This, UINT adapter,
                                                   D3DDEVTYPE type, D3DCAPS9 *caps) {
  (void)This;
  if (adapter || !caps || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  d3d9_caps(caps, type);
  return D3D_OK;
}

/* softgfx has no monitor handles. */
static HMONITOR STDMETHODCALLTYPE d3d9_GetAdapterMonitor(IDirect3D9Ex *This, UINT adapter) {
  (void)This;
  (void)adapter;
  return NULL;
}

/* Makes a device. */
static HRESULT STDMETHODCALLTYPE d3d9_CreateDevice(IDirect3D9Ex *This, UINT adapter,
                                                  D3DDEVTYPE type, HWND focus, DWORD flags,
                                                  D3DPRESENT_PARAMETERS *pp,
                                                  IDirect3DDevice9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (adapter || !pp || !dev_type_ok(type))
    return D3DERR_INVALIDCALL;
  return d3d9_device_create(This, type, focus, flags, pp, 0, (IDirect3DDevice9Ex **)out);
}

/* ---- IDirect3D9Ex ---- */

/* Gives 1 when the display mode filter f accepts the format. */
static int filter_ok(const D3DDISPLAYMODEFILTER *f) {
  return f && f->Size >= sizeof(*f) && mode_format_ok(f->Format) &&
         f->ScanLineOrdering != D3DSCANLINEORDERING_INTERLACED;
}

static UINT STDMETHODCALLTYPE d3d9_GetAdapterModeCountEx(IDirect3D9Ex *This, UINT adapter,
                                                         CONST D3DDISPLAYMODEFILTER *f) {
  return filter_ok(f) ? d3d9_GetAdapterModeCount(This, adapter, f->Format) : 0;
}

static HRESULT STDMETHODCALLTYPE d3d9_EnumAdapterModesEx(IDirect3D9Ex *This, UINT adapter,
                                                         CONST D3DDISPLAYMODEFILTER *f, UINT mode,
                                                         D3DDISPLAYMODEEX *m) {
  D3DDISPLAYMODE dm;
  HRESULT hr;
  if (!filter_ok(f) || !m || m->Size < sizeof(*m))
    return D3DERR_INVALIDCALL;
  hr = d3d9_EnumAdapterModes(This, adapter, f->Format, mode, &dm);
  if (FAILED(hr))
    return hr;
  m->Width = dm.Width;
  m->Height = dm.Height;
  m->RefreshRate = dm.RefreshRate;
  m->Format = dm.Format;
  m->ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
  return D3D_OK;
}

/* Fills the current display mode in the form of 9Ex. */
void d3d9_mode_ex(D3DDISPLAYMODEEX *m, D3DDISPLAYROTATION *rot) {
  uint32_t f;
  if (m) {
    d3dc_display_mode(&m->Width, &m->Height, &m->RefreshRate, &f);
    m->Format = (D3DFORMAT)f;
    m->ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
  }
  if (rot)
    *rot = D3DDISPLAYROTATION_IDENTITY;
}

static HRESULT STDMETHODCALLTYPE d3d9_GetAdapterDisplayModeEx(IDirect3D9Ex *This, UINT adapter,
                                                              D3DDISPLAYMODEEX *m,
                                                              D3DDISPLAYROTATION *rot) {
  (void)This;
  if (adapter || (m && m->Size < sizeof(*m)))
    return D3DERR_INVALIDCALL;
  d3d9_mode_ex(m, rot);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE d3d9_CreateDeviceEx(IDirect3D9Ex *This, UINT adapter,
                                                    D3DDEVTYPE type, HWND focus, DWORD flags,
                                                    D3DPRESENT_PARAMETERS *pp,
                                                    D3DDISPLAYMODEEX *mode,
                                                    IDirect3DDevice9Ex **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (adapter || !pp || !dev_type_ok(type) || (!pp->Windowed && !mode) ||
      (pp->Windowed && mode))
    return D3DERR_INVALIDCALL;
  return d3d9_device_create(This, type, focus, flags, pp, 1, out);
}

/* softgfx gives a fixed identifier to its adapter. */
static HRESULT STDMETHODCALLTYPE d3d9_GetAdapterLUID(IDirect3D9Ex *This, UINT adapter, LUID *l) {
  (void)This;
  if (adapter || !l)
    return D3DERR_INVALIDCALL;
  l->LowPart = 0x53474658; /* "SGFX" */
  l->HighPart = 0;
  return D3D_OK;
}

static const IDirect3D9ExVtbl d3d9_vtbl = {
    d3d9_QueryInterface,          d3d9_AddRef,
    d3d9_Release,                 d3d9_RegisterSoftwareDevice,
    d3d9_GetAdapterCount,         d3d9_GetAdapterIdentifier,
    d3d9_GetAdapterModeCount,     d3d9_EnumAdapterModes,
    d3d9_GetAdapterDisplayMode,   d3d9_CheckDeviceType,
    d3d9_CheckDeviceFormat,       d3d9_CheckDeviceMultiSampleType,
    d3d9_CheckDepthStencilMatch,  d3d9_CheckDeviceFormatConversion,
    d3d9_GetDeviceCaps,           d3d9_GetAdapterMonitor,
    d3d9_CreateDevice,            d3d9_GetAdapterModeCountEx,
    d3d9_EnumAdapterModesEx,      d3d9_GetAdapterDisplayModeEx,
    d3d9_CreateDeviceEx,          d3d9_GetAdapterLUID};

/* Makes a Direct3D 9 object (ex 1: a 9Ex object). */
static d3d9_object *make_object(UINT sdk, int ex) {
  d3d9_object *o;
  if (sdk != D3D_SDK_VERSION && sdk != D3D9b_SDK_VERSION)
    return NULL;
  o = (d3d9_object *)calloc(1, sizeof(*o));
  if (!o)
    return NULL;
  o->lpVtbl = &d3d9_vtbl;
  o->ref = 1;
  o->ex = ex;
  return o;
}

/* Makes the Direct3D 9 object. */
IDirect3D9 *WINAPI Direct3DCreate9(UINT sdk) {
  return (IDirect3D9 *)(void *)make_object(sdk, 0);
}

/* Makes the Direct3D 9Ex object. */
HRESULT WINAPI Direct3DCreate9Ex(UINT sdk, IDirect3D9Ex **out) {
  d3d9_object *o;
  if (!out)
    return D3DERR_INVALIDCALL;
  o = make_object(sdk, 1);
  *out = (IDirect3D9Ex *)(void *)o;
  if (!o)
    return sdk != D3D_SDK_VERSION && sdk != D3D9b_SDK_VERSION ? D3DERR_NOTAVAILABLE
                                                              : E_OUTOFMEMORY;
  return D3D_OK;
}

/* Fills the capabilities of softgfx. */
void d3d9_caps(D3DCAPS9 *c, D3DDEVTYPE type) {
  DWORD cmp = D3DPCMPCAPS_NEVER | D3DPCMPCAPS_LESS | D3DPCMPCAPS_EQUAL | D3DPCMPCAPS_LESSEQUAL |
              D3DPCMPCAPS_GREATER | D3DPCMPCAPS_NOTEQUAL | D3DPCMPCAPS_GREATEREQUAL |
              D3DPCMPCAPS_ALWAYS;
  DWORD blend = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR |
                D3DPBLENDCAPS_INVSRCCOLOR | D3DPBLENDCAPS_SRCALPHA | D3DPBLENDCAPS_INVSRCALPHA |
                D3DPBLENDCAPS_DESTALPHA | D3DPBLENDCAPS_INVDESTALPHA | D3DPBLENDCAPS_DESTCOLOR |
                D3DPBLENDCAPS_INVDESTCOLOR | D3DPBLENDCAPS_SRCALPHASAT |
                D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA |
                D3DPBLENDCAPS_BLENDFACTOR;
  DWORD filter = D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR |
                 D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR |
                 D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MAGFLINEAR;
  DWORD address = D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_MIRROR | D3DPTADDRESSCAPS_CLAMP |
                  D3DPTADDRESSCAPS_BORDER | D3DPTADDRESSCAPS_INDEPENDENTUV |
                  D3DPTADDRESSCAPS_MIRRORONCE;
  DWORD stencil = D3DSTENCILCAPS_KEEP | D3DSTENCILCAPS_ZERO | D3DSTENCILCAPS_REPLACE |
                  D3DSTENCILCAPS_INCRSAT | D3DSTENCILCAPS_DECRSAT | D3DSTENCILCAPS_INVERT |
                  D3DSTENCILCAPS_INCR | D3DSTENCILCAPS_DECR | D3DSTENCILCAPS_TWOSIDED;
  memset(c, 0, sizeof(*c));
  c->DeviceType = type;
  c->AdapterOrdinal = 0;
  c->Caps2 = D3DCAPS2_CANRENDERWINDOWED | D3DCAPS2_DYNAMICTEXTURES | D3DCAPS2_FULLSCREENGAMMA |
             D3DCAPS2_CANAUTOGENMIPMAP;
  c->Caps3 = D3DCAPS3_COPY_TO_VIDMEM | D3DCAPS3_COPY_TO_SYSTEMMEM;
  c->PresentationIntervals = D3DPRESENT_INTERVAL_IMMEDIATE | D3DPRESENT_INTERVAL_ONE;
  c->DevCaps = D3DDEVCAPS_EXECUTESYSTEMMEMORY | D3DDEVCAPS_TLVERTEXSYSTEMMEMORY |
               D3DDEVCAPS_TEXTURESYSTEMMEMORY | D3DDEVCAPS_DRAWPRIMTLVERTEX |
               D3DDEVCAPS_CANRENDERAFTERFLIP | D3DDEVCAPS_DRAWPRIMITIVES2 |
               D3DDEVCAPS_DRAWPRIMITIVES2EX | D3DDEVCAPS_HWTRANSFORMANDLIGHT |
               D3DDEVCAPS_HWRASTERIZATION | D3DDEVCAPS_PUREDEVICE;
  c->PrimitiveMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW |
                         D3DPMISCCAPS_CULLCCW | D3DPMISCCAPS_COLORWRITEENABLE |
                         D3DPMISCCAPS_BLENDOP | D3DPMISCCAPS_CLIPTLVERTS |
                         D3DPMISCCAPS_PERSTAGECONSTANT | D3DPMISCCAPS_SEPARATEALPHABLEND |
                         D3DPMISCCAPS_MRTINDEPENDENTBITDEPTHS |
                         D3DPMISCCAPS_MRTPOSTPIXELSHADERBLENDING;
  c->RasterCaps = D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_FOGVERTEX | D3DPRASTERCAPS_FOGTABLE |
                  D3DPRASTERCAPS_MIPMAPLODBIAS | D3DPRASTERCAPS_ZFOG |
                  D3DPRASTERCAPS_COLORPERSPECTIVE | D3DPRASTERCAPS_SCISSORTEST |
                  D3DPRASTERCAPS_SLOPESCALEDEPTHBIAS | D3DPRASTERCAPS_DEPTHBIAS;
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
  c->StencilCaps = stencil;
  c->FVFCaps = 8 | D3DFVFCAPS_DONOTSTRIPELEMENTS | D3DFVFCAPS_PSIZE;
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
  c->MaxStreamStride = 508;
  c->VertexShaderVersion = D3DVS_VERSION(3, 0);
  c->MaxVertexShaderConst = D3D9_VS_CONSTS;
  c->PixelShaderVersion = D3DPS_VERSION(3, 0);
  c->PixelShader1xMaxValue = 8.0f;
  c->DevCaps2 = D3DDEVCAPS2_STREAMOFFSET | D3DDEVCAPS2_CAN_STRETCHRECT_FROM_TEXTURES |
                D3DDEVCAPS2_VERTEXELEMENTSCANSHARESTREAMOFFSET;
  c->MasterAdapterOrdinal = 0;
  c->AdapterOrdinalInGroup = 0;
  c->NumberOfAdaptersInGroup = 1;
  c->DeclTypes = D3DDTCAPS_UBYTE4 | D3DDTCAPS_UBYTE4N | D3DDTCAPS_SHORT2N | D3DDTCAPS_SHORT4N |
                 D3DDTCAPS_USHORT2N | D3DDTCAPS_USHORT4N | D3DDTCAPS_UDEC3 | D3DDTCAPS_DEC3N |
                 D3DDTCAPS_FLOAT16_2 | D3DDTCAPS_FLOAT16_4;
  c->NumSimultaneousRTs = D3D9_RTS;
  c->StretchRectFilterCaps = D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR |
                             D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MAGFLINEAR;
  /* Shader model 3: the GLSL compiler of softgl has no fixed limits. */
  c->VS20Caps.Caps = D3DVS20CAPS_PREDICATION;
  c->VS20Caps.DynamicFlowControlDepth = D3DVS20_MAX_DYNAMICFLOWCONTROLDEPTH;
  c->VS20Caps.NumTemps = D3DVS20_MAX_NUMTEMPS;
  c->VS20Caps.StaticFlowControlDepth = D3DVS20_MAX_STATICFLOWCONTROLDEPTH;
  c->PS20Caps.Caps = D3DPS20CAPS_ARBITRARYSWIZZLE | D3DPS20CAPS_GRADIENTINSTRUCTIONS |
                     D3DPS20CAPS_PREDICATION | D3DPS20CAPS_NODEPENDENTREADLIMIT |
                     D3DPS20CAPS_NOTEXINSTRUCTIONLIMIT;
  c->PS20Caps.DynamicFlowControlDepth = D3DPS20_MAX_DYNAMICFLOWCONTROLDEPTH;
  c->PS20Caps.NumTemps = D3DPS20_MAX_NUMTEMPS;
  c->PS20Caps.StaticFlowControlDepth = D3DPS20_MAX_STATICFLOWCONTROLDEPTH;
  c->PS20Caps.NumInstructionSlots = D3DPS20_MAX_NUMINSTRUCTIONSLOTS;
  c->MaxVShaderInstructionsExecuted = 0xFFFF;
  c->MaxPShaderInstructionsExecuted = 0xFFFF;
  c->MaxVertexShader30InstructionSlots = D3DMIN30SHADERINSTRUCTIONS;
  c->MaxPixelShader30InstructionSlots = D3DMIN30SHADERINSTRUCTIONS;
}

/* Fills the presentation parameters of the core. */
int d3d9_present_params(d3dc_present *out, const D3DPRESENT_PARAMETERS *pp, int ex) {
  UINT max = ex ? D3DPRESENT_BACK_BUFFERS_MAX_EX : D3DPRESENT_BACK_BUFFERS_MAX;
  D3DSWAPEFFECT last = ex ? D3DSWAPEFFECT_FLIPEX : D3DSWAPEFFECT_COPY;
  if (!pp || pp->BackBufferCount > max || pp->SwapEffect < D3DSWAPEFFECT_DISCARD ||
      pp->SwapEffect > last ||
      (pp->MultiSampleType != D3DMULTISAMPLE_NONE && pp->SwapEffect != D3DSWAPEFFECT_DISCARD))
    return 0;
  memset(out, 0, sizeof(*out));
  out->width = pp->BackBufferWidth;
  out->height = pp->BackBufferHeight;
  out->format = pp->BackBufferFormat;
  out->count = pp->BackBufferCount ? pp->BackBufferCount : 1;
  /* softgfx copies the back buffer for each swap effect. */
  out->swap_effect = pp->SwapEffect > D3DSWAPEFFECT_COPY ? D3DSWAPEFFECT_COPY : pp->SwapEffect;
  out->hwnd = pp->hDeviceWindow;
  out->windowed = pp->Windowed;
  out->auto_ds = pp->EnableAutoDepthStencil;
  out->ds_format = pp->AutoDepthStencilFormat;
  out->flags = pp->Flags;
  out->interval = pp->PresentationInterval;
  if (out->windowed && out->format == D3DFMT_UNKNOWN) {
    UINT w, h, r;
    uint32_t f;
    d3dc_display_mode(&w, &h, &r, &f);
    out->format = f;
  }
  return 1;
}

D3D9_METHODS_END
