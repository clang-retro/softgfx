/* ddraw.h - DirectDraw of DirectX 3 and 5, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectDraw API reference. It
 * has the types, the constants, the error codes and the interfaces
 * IDirectDraw, IDirectDraw2, IDirectDrawSurface (1 to 3),
 * IDirectDrawPalette and IDirectDrawClipper.
 *
 * In C, call a method through the table of the object:
 *   dd->lpVtbl->CreateSurface(dd, &desc, &surface, NULL);
 * The IDirectDraw_CreateSurface(dd, ...) macros do the same.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DDRAW_INCLUDED__
#define __DDRAW_INCLUDED__

#include "sgfx_win.h"

#if defined(_WIN32)
#include <objbase.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DIRECTDRAW_VERSION
#define DIRECTDRAW_VERSION 0x0500
#endif

/* The unions of the structures have no name in C11 and C++. With
 * NONAMELESSUNION, they have the names u1 to u5. */
#ifdef NONAMELESSUNION
#define SGFX_U1 u1
#define SGFX_U2 u2
#define SGFX_U3 u3
#define SGFX_U4 u4
#define SGFX_U5 u5
#else
#define SGFX_U1
#define SGFX_U2
#define SGFX_U3
#define SGFX_U4
#define SGFX_U5
#endif

/* Region data for clippers. Win32 has it in <windows.h>. */
#if !defined(_WIN32)
#ifndef RDH_RECTANGLES
#define RDH_RECTANGLES 1
typedef struct _RGNDATAHEADER {
  DWORD dwSize;
  DWORD iType;
  DWORD nCount;
  DWORD nRgnSize;
  RECT rcBound;
} RGNDATAHEADER;
typedef struct _RGNDATA {
  RGNDATAHEADER rdh;
  char Buffer[1];
} RGNDATA, FAR *LPRGNDATA;
#endif
#endif

/* The interface IDs. */
DEFINE_GUID(IID_IDirectDraw, 0x6C14DB80, 0xA733, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5,
            0x60);
DEFINE_GUID(IID_IDirectDraw2, 0xB3A6F3E0, 0x2B43, 0x11CF, 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33,
            0x56);
DEFINE_GUID(IID_IDirectDrawSurface, 0x6C14DB81, 0xA733, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B,
            0xE5, 0x60);
DEFINE_GUID(IID_IDirectDrawSurface2, 0x57805885, 0x6EEC, 0x11CF, 0x94, 0x41, 0xA8, 0x23, 0x03, 0xC1,
            0x0E, 0x27);
DEFINE_GUID(IID_IDirectDrawSurface3, 0xDA044E00, 0x69B2, 0x11D0, 0xA1, 0xD5, 0x00, 0xAA, 0x00, 0xB8,
            0xDF, 0xBB);
DEFINE_GUID(IID_IDirectDrawPalette, 0x6C14DB84, 0xA733, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B,
            0xE5, 0x60);
DEFINE_GUID(IID_IDirectDrawClipper, 0x6C14DB85, 0xA733, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B,
            0xE5, 0x60);

typedef struct IDirectDraw FAR *LPDIRECTDRAW;
typedef struct IDirectDraw2 FAR *LPDIRECTDRAW2;
typedef struct IDirectDrawSurface FAR *LPDIRECTDRAWSURFACE;
typedef struct IDirectDrawSurface2 FAR *LPDIRECTDRAWSURFACE2;
typedef struct IDirectDrawSurface3 FAR *LPDIRECTDRAWSURFACE3;
typedef struct IDirectDrawPalette FAR *LPDIRECTDRAWPALETTE;
typedef struct IDirectDrawClipper FAR *LPDIRECTDRAWCLIPPER;

/* Four-character codes. */
#ifndef MAKEFOURCC
#define MAKEFOURCC(c0, c1, c2, c3)                                                                 \
  ((DWORD)(BYTE)(c0) | ((DWORD)(BYTE)(c1) << 8) | ((DWORD)(BYTE)(c2) << 16) |                     \
   ((DWORD)(BYTE)(c3) << 24))
#endif

/* Structures. */

typedef struct _DDCOLORKEY {
  DWORD dwColorSpaceLowValue;
  DWORD dwColorSpaceHighValue;
} DDCOLORKEY, FAR *LPDDCOLORKEY;

typedef struct _DDSCAPS {
  DWORD dwCaps;
} DDSCAPS, FAR *LPDDSCAPS;

typedef struct _DDPIXELFORMAT {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwFourCC;
  union {
    DWORD dwRGBBitCount;
    DWORD dwYUVBitCount;
    DWORD dwZBufferBitDepth;
    DWORD dwAlphaBitDepth;
  } SGFX_U1;
  union {
    DWORD dwRBitMask;
    DWORD dwYBitMask;
  } SGFX_U2;
  union {
    DWORD dwGBitMask;
    DWORD dwUBitMask;
  } SGFX_U3;
  union {
    DWORD dwBBitMask;
    DWORD dwVBitMask;
  } SGFX_U4;
  union {
    DWORD dwRGBAlphaBitMask;
    DWORD dwYUVAlphaBitMask;
  } SGFX_U5;
} DDPIXELFORMAT, FAR *LPDDPIXELFORMAT;

typedef struct _DDSURFACEDESC {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwHeight;
  DWORD dwWidth;
  union {
    LONG lPitch;
    DWORD dwLinearSize;
  } SGFX_U1;
  DWORD dwBackBufferCount;
  union {
    DWORD dwMipMapCount;
    DWORD dwZBufferBitDepth;
    DWORD dwRefreshRate;
  } SGFX_U2;
  DWORD dwAlphaBitDepth;
  DWORD dwReserved;
  LPVOID lpSurface;
  DDCOLORKEY ddckCKDestOverlay;
  DDCOLORKEY ddckCKDestBlt;
  DDCOLORKEY ddckCKSrcOverlay;
  DDCOLORKEY ddckCKSrcBlt;
  DDPIXELFORMAT ddpfPixelFormat;
  DDSCAPS ddsCaps;
} DDSURFACEDESC, FAR *LPDDSURFACEDESC;

typedef struct _DDBLTFX {
  DWORD dwSize;
  DWORD dwDDFX;
  DWORD dwROP;
  DWORD dwDDROP;
  DWORD dwRotationAngle;
  DWORD dwZBufferOpCode;
  DWORD dwZBufferLow;
  DWORD dwZBufferHigh;
  DWORD dwZBufferBaseDest;
  DWORD dwZDestConstBitDepth;
  union {
    DWORD dwZDestConst;
    LPDIRECTDRAWSURFACE lpDDSZBufferDest;
  } SGFX_U1;
  DWORD dwZSrcConstBitDepth;
  union {
    DWORD dwZSrcConst;
    LPDIRECTDRAWSURFACE lpDDSZBufferSrc;
  } SGFX_U2;
  DWORD dwAlphaEdgeBlendBitDepth;
  DWORD dwAlphaEdgeBlend;
  DWORD dwReserved;
  DWORD dwAlphaDestConstBitDepth;
  union {
    DWORD dwAlphaDestConst;
    LPDIRECTDRAWSURFACE lpDDSAlphaDest;
  } SGFX_U3;
  DWORD dwAlphaSrcConstBitDepth;
  union {
    DWORD dwAlphaSrcConst;
    LPDIRECTDRAWSURFACE lpDDSAlphaSrc;
  } SGFX_U4;
  union {
    DWORD dwFillColor;
    DWORD dwFillDepth;
    DWORD dwFillPixel;
    LPDIRECTDRAWSURFACE lpDDSPattern;
  } SGFX_U5;
  DDCOLORKEY ddckDestColorkey;
  DDCOLORKEY ddckSrcColorkey;
} DDBLTFX, FAR *LPDDBLTFX;

typedef struct _DDBLTBATCH {
  LPRECT lprDest;
  LPDIRECTDRAWSURFACE lpDDSSrc;
  LPRECT lprSrc;
  DWORD dwFlags;
  LPDDBLTFX lpDDBltFx;
} DDBLTBATCH, FAR *LPDDBLTBATCH;

typedef struct _DDOVERLAYFX {
  DWORD dwSize;
  DWORD dwAlphaEdgeBlendBitDepth;
  DWORD dwAlphaEdgeBlend;
  DWORD dwReserved;
  DWORD dwAlphaDestConstBitDepth;
  union {
    DWORD dwAlphaDestConst;
    LPDIRECTDRAWSURFACE lpDDSAlphaDest;
  } SGFX_U1;
  DWORD dwAlphaSrcConstBitDepth;
  union {
    DWORD dwAlphaSrcConst;
    LPDIRECTDRAWSURFACE lpDDSAlphaSrc;
  } SGFX_U2;
  DDCOLORKEY dckDestColorkey;
  DDCOLORKEY dckSrcColorkey;
  DWORD dwDDFX;
  DWORD dwFlags;
} DDOVERLAYFX, FAR *LPDDOVERLAYFX;

/* The capabilities of DirectX 5. DDCAPS_DX3 has the size of the
 * DirectX 3 structure: GetCaps fills only the dwSize bytes that the
 * program gives. */
typedef struct _DDCAPS {
  DWORD dwSize;
  DWORD dwCaps;
  DWORD dwCaps2;
  DWORD dwCKeyCaps;
  DWORD dwFXCaps;
  DWORD dwFXAlphaCaps;
  DWORD dwPalCaps;
  DWORD dwSVCaps;
  DWORD dwAlphaBltConstBitDepths;
  DWORD dwAlphaBltPixelBitDepths;
  DWORD dwAlphaBltSurfaceBitDepths;
  DWORD dwAlphaOverlayConstBitDepths;
  DWORD dwAlphaOverlayPixelBitDepths;
  DWORD dwAlphaOverlaySurfaceBitDepths;
  DWORD dwZBufferBitDepths;
  DWORD dwVidMemTotal;
  DWORD dwVidMemFree;
  DWORD dwMaxVisibleOverlays;
  DWORD dwCurrVisibleOverlays;
  DWORD dwNumFourCCCodes;
  DWORD dwAlignBoundarySrc;
  DWORD dwAlignSizeSrc;
  DWORD dwAlignBoundaryDest;
  DWORD dwAlignSizeDest;
  DWORD dwAlignStrideAlign;
  DWORD dwRops[8];
  DDSCAPS ddsCaps;
  DWORD dwMinOverlayStretch;
  DWORD dwMaxOverlayStretch;
  DWORD dwMinLiveVideoStretch;
  DWORD dwMaxLiveVideoStretch;
  DWORD dwMinHwCodecStretch;
  DWORD dwMaxHwCodecStretch;
  DWORD dwReserved1;
  DWORD dwReserved2;
  DWORD dwReserved3;
  DWORD dwSVBCaps;
  DWORD dwSVBCKeyCaps;
  DWORD dwSVBFXCaps;
  DWORD dwSVBRops[8];
  DWORD dwVSBCaps;
  DWORD dwVSBCKeyCaps;
  DWORD dwVSBFXCaps;
  DWORD dwVSBRops[8];
  DWORD dwSSBCaps;
  DWORD dwSSBCKeyCaps;
  DWORD dwSSBFXCaps;
  DWORD dwSSBRops[8];
  DWORD dwMaxVideoPorts;
  DWORD dwCurrVideoPorts;
  DWORD dwSVBCaps2;
} DDCAPS, FAR *LPDDCAPS;

/* The size of the DirectX 3 DDCAPS: the fields up to dwSSBRops. */
#define DDCAPS_DX3_SIZE (76 * sizeof(DWORD))

/* Callbacks. */
typedef BOOL(FAR PASCAL *LPDDENUMCALLBACKA)(GUID FAR *lpGUID, LPSTR lpDriverDescription,
                                            LPSTR lpDriverName, LPVOID lpContext);
typedef LPDDENUMCALLBACKA LPDDENUMCALLBACK;
typedef HRESULT(FAR PASCAL *LPDDENUMMODESCALLBACK)(LPDDSURFACEDESC lpDDSurfaceDesc,
                                                   LPVOID lpContext);
typedef HRESULT(FAR PASCAL *LPDDENUMSURFACESCALLBACK)(LPDIRECTDRAWSURFACE lpDDSurface,
                                                      LPDDSURFACEDESC lpDDSurfaceDesc,
                                                      LPVOID lpContext);

#define DDENUMRET_CANCEL 0
#define DDENUMRET_OK 1

/* DDSURFACEDESC.dwFlags */
#define DDSD_CAPS 0x00000001L
#define DDSD_HEIGHT 0x00000002L
#define DDSD_WIDTH 0x00000004L
#define DDSD_PITCH 0x00000008L
#define DDSD_BACKBUFFERCOUNT 0x00000020L
#define DDSD_ZBUFFERBITDEPTH 0x00000040L
#define DDSD_ALPHABITDEPTH 0x00000080L
#define DDSD_LPSURFACE 0x00000800L
#define DDSD_PIXELFORMAT 0x00001000L
#define DDSD_CKDESTOVERLAY 0x00002000L
#define DDSD_CKDESTBLT 0x00004000L
#define DDSD_CKSRCOVERLAY 0x00008000L
#define DDSD_CKSRCBLT 0x00010000L
#define DDSD_MIPMAPCOUNT 0x00020000L
#define DDSD_REFRESHRATE 0x00040000L
#define DDSD_LINEARSIZE 0x00080000L
#define DDSD_ALL 0x000FF9EEL

/* DDSCAPS.dwCaps */
#define DDSCAPS_ALPHA 0x00000002L
#define DDSCAPS_BACKBUFFER 0x00000004L
#define DDSCAPS_COMPLEX 0x00000008L
#define DDSCAPS_FLIP 0x00000010L
#define DDSCAPS_FRONTBUFFER 0x00000020L
#define DDSCAPS_OFFSCREENPLAIN 0x00000040L
#define DDSCAPS_OVERLAY 0x00000080L
#define DDSCAPS_PALETTE 0x00000100L
#define DDSCAPS_PRIMARYSURFACE 0x00000200L
#define DDSCAPS_SYSTEMMEMORY 0x00000800L
#define DDSCAPS_TEXTURE 0x00001000L
#define DDSCAPS_3DDEVICE 0x00002000L
#define DDSCAPS_VIDEOMEMORY 0x00004000L
#define DDSCAPS_VISIBLE 0x00008000L
#define DDSCAPS_WRITEONLY 0x00010000L
#define DDSCAPS_ZBUFFER 0x00020000L
#define DDSCAPS_OWNDC 0x00040000L
#define DDSCAPS_LIVEVIDEO 0x00080000L
#define DDSCAPS_HWCODEC 0x00100000L
#define DDSCAPS_MODEX 0x00200000L
#define DDSCAPS_MIPMAP 0x00400000L
#define DDSCAPS_ALLOCONLOAD 0x04000000L
#define DDSCAPS_VIDEOPORT 0x08000000L
#define DDSCAPS_LOCALVIDMEM 0x10000000L
#define DDSCAPS_NONLOCALVIDMEM 0x20000000L
#define DDSCAPS_STANDARDVGAMODE 0x40000000L
#define DDSCAPS_OPTIMIZED 0x80000000L

/* DDPIXELFORMAT.dwFlags */
#define DDPF_ALPHAPIXELS 0x00000001L
#define DDPF_ALPHA 0x00000002L
#define DDPF_FOURCC 0x00000004L
#define DDPF_PALETTEINDEXED4 0x00000008L
#define DDPF_PALETTEINDEXEDTO8 0x00000010L
#define DDPF_PALETTEINDEXED8 0x00000020L
#define DDPF_RGB 0x00000040L
#define DDPF_COMPRESSED 0x00000080L
#define DDPF_RGBTOYUV 0x00000100L
#define DDPF_YUV 0x00000200L
#define DDPF_ZBUFFER 0x00000400L
#define DDPF_PALETTEINDEXED1 0x00000800L
#define DDPF_PALETTEINDEXED2 0x00001000L
#define DDPF_ZPIXELS 0x00002000L

/* SetCooperativeLevel */
#define DDSCL_FULLSCREEN 0x00000001L
#define DDSCL_ALLOWREBOOT 0x00000002L
#define DDSCL_NOWINDOWCHANGES 0x00000004L
#define DDSCL_NORMAL 0x00000008L
#define DDSCL_EXCLUSIVE 0x00000010L
#define DDSCL_ALLOWMODEX 0x00000040L
#define DDSCL_SETFOCUSWINDOW 0x00000080L
#define DDSCL_SETDEVICEWINDOW 0x00000100L
#define DDSCL_CREATEDEVICEWINDOW 0x00000200L
#define DDSCL_MULTITHREADED 0x00000400L
#define DDSCL_FPUSETUP 0x00000800L

/* Blt */
#define DDBLT_ALPHADEST 0x00000001L
#define DDBLT_ALPHASRC 0x00000020L
#define DDBLT_ASYNC 0x00000200L
#define DDBLT_COLORFILL 0x00000400L
#define DDBLT_DDFX 0x00000800L
#define DDBLT_DDROPS 0x00001000L
#define DDBLT_KEYDEST 0x00002000L
#define DDBLT_KEYDESTOVERRIDE 0x00004000L
#define DDBLT_KEYSRC 0x00008000L
#define DDBLT_KEYSRCOVERRIDE 0x00010000L
#define DDBLT_ROP 0x00020000L
#define DDBLT_ROTATIONANGLE 0x00040000L
#define DDBLT_ZBUFFER 0x00080000L
#define DDBLT_WAIT 0x01000000L
#define DDBLT_DEPTHFILL 0x02000000L

/* BltFast */
#define DDBLTFAST_NOCOLORKEY 0x00000000L
#define DDBLTFAST_SRCCOLORKEY 0x00000001L
#define DDBLTFAST_DESTCOLORKEY 0x00000002L
#define DDBLTFAST_WAIT 0x00000010L

/* DDBLTFX.dwDDFX */
#define DDBLTFX_ARITHSTRETCHY 0x00000001L
#define DDBLTFX_MIRRORLEFTRIGHT 0x00000002L
#define DDBLTFX_MIRRORUPDOWN 0x00000004L
#define DDBLTFX_NOTEARING 0x00000008L
#define DDBLTFX_ROTATE180 0x00000010L
#define DDBLTFX_ROTATE270 0x00000020L
#define DDBLTFX_ROTATE90 0x00000040L

/* Flip */
#define DDFLIP_WAIT 0x00000001L
#define DDFLIP_EVEN 0x00000002L
#define DDFLIP_ODD 0x00000004L

/* Lock */
#define DDLOCK_SURFACEMEMORYPTR 0x00000000L
#define DDLOCK_WAIT 0x00000001L
#define DDLOCK_EVENT 0x00000002L
#define DDLOCK_READONLY 0x00000010L
#define DDLOCK_WRITEONLY 0x00000020L
#define DDLOCK_NOSYSLOCK 0x00000800L

/* SetColorKey and GetColorKey */
#define DDCKEY_COLORSPACE 0x00000001L
#define DDCKEY_DESTBLT 0x00000002L
#define DDCKEY_DESTOVERLAY 0x00000004L
#define DDCKEY_SRCBLT 0x00000008L
#define DDCKEY_SRCOVERLAY 0x00000010L

/* Palettes */
#define DDPCAPS_4BIT 0x00000001L
#define DDPCAPS_8BITENTRIES 0x00000002L
#define DDPCAPS_8BIT 0x00000004L
#define DDPCAPS_INITIALIZE 0x00000008L
#define DDPCAPS_PRIMARYSURFACE 0x00000010L
#define DDPCAPS_PRIMARYSURFACELEFT 0x00000020L
#define DDPCAPS_ALLOW256 0x00000040L
#define DDPCAPS_VSYNC 0x00000080L
#define DDPCAPS_1BIT 0x00000100L
#define DDPCAPS_2BIT 0x00000200L

/* WaitForVerticalBlank */
#define DDWAITVB_BLOCKBEGIN 0x00000001L
#define DDWAITVB_BLOCKBEGINEVENT 0x00000002L
#define DDWAITVB_BLOCKEND 0x00000004L

/* EnumDisplayModes and EnumSurfaces */
#define DDEDM_REFRESHRATES 0x00000001L
#define DDEDM_STANDARDVGAMODES 0x00000002L
#define DDENUMSURFACES_ALL 0x00000001L
#define DDENUMSURFACES_MATCH 0x00000002L
#define DDENUMSURFACES_NOMATCH 0x00000004L
#define DDENUMSURFACES_CANBECREATED 0x00000008L
#define DDENUMSURFACES_DOESEXIST 0x00000010L

/* SetDisplayMode of IDirectDraw2 */
#define DDSDM_STANDARDVGAMODE 0x00000001L

/* Bit depths (dwZBufferBitDepths and the bit depths of DDCAPS). */
#define DDBD_1 0x00004000L
#define DDBD_2 0x00002000L
#define DDBD_4 0x00001000L
#define DDBD_8 0x00000800L
#define DDBD_16 0x00000400L
#define DDBD_24 0x00000200L
#define DDBD_32 0x00000100L

/* DDCAPS.dwCaps */
#define DDCAPS_3D 0x00000001L
#define DDCAPS_BLT 0x00000040L
#define DDCAPS_BLTQUEUE 0x00000080L
#define DDCAPS_BLTFOURCC 0x00000100L
#define DDCAPS_BLTSTRETCH 0x00000200L
#define DDCAPS_GDI 0x00000400L
#define DDCAPS_OVERLAY 0x00000800L
#define DDCAPS_PALETTE 0x00008000L
#define DDCAPS_PALETTEVSYNC 0x00010000L
#define DDCAPS_READSCANLINE 0x00020000L
#define DDCAPS_COLORKEY 0x00400000L
#define DDCAPS_ALPHA 0x00800000L
#define DDCAPS_NOHARDWARE 0x02000000L
#define DDCAPS_BLTCOLORFILL 0x04000000L
#define DDCAPS_CANCLIP 0x20000000L
#define DDCAPS_CANCLIPSTRETCHED 0x40000000L
#define DDCAPS_CANBLTSYSMEM 0x80000000L

/* DDCAPS.dwCKeyCaps */
#define DDCKEYCAPS_DESTBLT 0x00000001L
#define DDCKEYCAPS_SRCBLT 0x00000200L

/* DDCAPS.dwFXCaps */
#define DDFXCAPS_BLTMIRRORLEFTRIGHT 0x00000010L
#define DDFXCAPS_BLTMIRRORUPDOWN 0x00000020L

/* Error codes. */
#ifndef MAKE_HRESULT
#define MAKE_HRESULT(sev, fac, code)                                                               \
  ((HRESULT)(((unsigned long)(sev) << 31) | ((unsigned long)(fac) << 16) | ((unsigned long)(code))))
#endif
#ifndef CLASS_E_NOAGGREGATION
#define CLASS_E_NOAGGREGATION ((HRESULT)0x80040110L)
#endif
#ifndef S_FALSE
#define S_FALSE ((HRESULT)1L)
#endif
#define _FACDD 0x876
#define MAKE_DDHRESULT(code) MAKE_HRESULT(1, _FACDD, code)

#define DD_OK 0
#define DD_FALSE S_FALSE
#define DDERR_ALREADYINITIALIZED MAKE_DDHRESULT(5)
#define DDERR_CANNOTATTACHSURFACE MAKE_DDHRESULT(10)
#define DDERR_CANNOTDETACHSURFACE MAKE_DDHRESULT(20)
#define DDERR_CURRENTLYNOTAVAIL MAKE_DDHRESULT(40)
#define DDERR_EXCEPTION MAKE_DDHRESULT(55)
#define DDERR_GENERIC E_FAIL
#define DDERR_HEIGHTALIGN MAKE_DDHRESULT(90)
#define DDERR_INCOMPATIBLEPRIMARY MAKE_DDHRESULT(95)
#define DDERR_INVALIDCAPS MAKE_DDHRESULT(100)
#define DDERR_INVALIDCLIPLIST MAKE_DDHRESULT(110)
#define DDERR_INVALIDMODE MAKE_DDHRESULT(120)
#define DDERR_INVALIDOBJECT MAKE_DDHRESULT(130)
#define DDERR_INVALIDPARAMS E_INVALIDARG
#define DDERR_INVALIDPIXELFORMAT MAKE_DDHRESULT(145)
#define DDERR_INVALIDRECT MAKE_DDHRESULT(150)
#define DDERR_LOCKEDSURFACES MAKE_DDHRESULT(160)
#define DDERR_NO3D MAKE_DDHRESULT(170)
#define DDERR_NOALPHAHW MAKE_DDHRESULT(180)
#define DDERR_NOCLIPLIST MAKE_DDHRESULT(205)
#define DDERR_NOCOLORCONVHW MAKE_DDHRESULT(210)
#define DDERR_NOCOOPERATIVELEVELSET MAKE_DDHRESULT(212)
#define DDERR_NOCOLORKEY MAKE_DDHRESULT(215)
#define DDERR_NOCOLORKEYHW MAKE_DDHRESULT(220)
#define DDERR_NODIRECTDRAWSUPPORT MAKE_DDHRESULT(222)
#define DDERR_NOEXCLUSIVEMODE MAKE_DDHRESULT(225)
#define DDERR_NOFLIPHW MAKE_DDHRESULT(230)
#define DDERR_NOGDI MAKE_DDHRESULT(240)
#define DDERR_NOMIRRORHW MAKE_DDHRESULT(250)
#define DDERR_NOTFOUND MAKE_DDHRESULT(255)
#define DDERR_NOOVERLAYHW MAKE_DDHRESULT(260)
#define DDERR_NORASTEROPHW MAKE_DDHRESULT(280)
#define DDERR_NOROTATIONHW MAKE_DDHRESULT(290)
#define DDERR_NOSTRETCHHW MAKE_DDHRESULT(310)
#define DDERR_NOT4BITCOLOR MAKE_DDHRESULT(316)
#define DDERR_NOT4BITCOLORINDEX MAKE_DDHRESULT(317)
#define DDERR_NOT8BITCOLOR MAKE_DDHRESULT(320)
#define DDERR_NOTEXTUREHW MAKE_DDHRESULT(330)
#define DDERR_NOVSYNCHW MAKE_DDHRESULT(335)
#define DDERR_NOZBUFFERHW MAKE_DDHRESULT(340)
#define DDERR_NOZOVERLAYHW MAKE_DDHRESULT(350)
#define DDERR_OUTOFCAPS MAKE_DDHRESULT(360)
#define DDERR_OUTOFMEMORY E_OUTOFMEMORY
#define DDERR_OUTOFVIDEOMEMORY MAKE_DDHRESULT(380)
#define DDERR_OVERLAYCANTCLIP MAKE_DDHRESULT(382)
#define DDERR_OVERLAYCOLORKEYONLYONEACTIVE MAKE_DDHRESULT(384)
#define DDERR_PALETTEBUSY MAKE_DDHRESULT(387)
#define DDERR_COLORKEYNOTSET MAKE_DDHRESULT(400)
#define DDERR_SURFACEALREADYATTACHED MAKE_DDHRESULT(410)
#define DDERR_SURFACEALREADYDEPENDENT MAKE_DDHRESULT(420)
#define DDERR_SURFACEBUSY MAKE_DDHRESULT(430)
#define DDERR_CANTLOCKSURFACE MAKE_DDHRESULT(435)
#define DDERR_SURFACEISOBSCURED MAKE_DDHRESULT(440)
#define DDERR_SURFACELOST MAKE_DDHRESULT(450)
#define DDERR_SURFACENOTATTACHED MAKE_DDHRESULT(460)
#define DDERR_TOOBIGHEIGHT MAKE_DDHRESULT(470)
#define DDERR_TOOBIGSIZE MAKE_DDHRESULT(480)
#define DDERR_TOOBIGWIDTH MAKE_DDHRESULT(490)
#define DDERR_UNSUPPORTED E_NOTIMPL
#define DDERR_UNSUPPORTEDFORMAT MAKE_DDHRESULT(510)
#define DDERR_UNSUPPORTEDMASK MAKE_DDHRESULT(520)
#define DDERR_VERTICALBLANKINPROGRESS MAKE_DDHRESULT(537)
#define DDERR_WASSTILLDRAWING MAKE_DDHRESULT(540)
#define DDERR_XALIGN MAKE_DDHRESULT(560)
#define DDERR_INVALIDDIRECTDRAWGUID MAKE_DDHRESULT(561)
#define DDERR_DIRECTDRAWALREADYCREATED MAKE_DDHRESULT(562)
#define DDERR_NODIRECTDRAWHW MAKE_DDHRESULT(563)
#define DDERR_PRIMARYSURFACEALREADYEXISTS MAKE_DDHRESULT(564)
#define DDERR_NOEMULATION MAKE_DDHRESULT(565)
#define DDERR_REGIONTOOSMALL MAKE_DDHRESULT(566)
#define DDERR_CLIPPERISUSINGHWND MAKE_DDHRESULT(567)
#define DDERR_NOCLIPPERATTACHED MAKE_DDHRESULT(568)
#define DDERR_NOHWND MAKE_DDHRESULT(569)
#define DDERR_HWNDSUBCLASSED MAKE_DDHRESULT(570)
#define DDERR_HWNDALREADYSET MAKE_DDHRESULT(571)
#define DDERR_NOPALETTEATTACHED MAKE_DDHRESULT(572)
#define DDERR_NOPALETTEHW MAKE_DDHRESULT(573)
#define DDERR_BLTFASTCANTCLIP MAKE_DDHRESULT(574)
#define DDERR_NOBLTHW MAKE_DDHRESULT(575)
#define DDERR_NODDROPSHW MAKE_DDHRESULT(576)
#define DDERR_OVERLAYNOTVISIBLE MAKE_DDHRESULT(577)
#define DDERR_NOOVERLAYDEST MAKE_DDHRESULT(578)
#define DDERR_INVALIDPOSITION MAKE_DDHRESULT(579)
#define DDERR_NOTAOVERLAYSURFACE MAKE_DDHRESULT(580)
#define DDERR_EXCLUSIVEMODEALREADYSET MAKE_DDHRESULT(581)
#define DDERR_NOTFLIPPABLE MAKE_DDHRESULT(582)
#define DDERR_CANTDUPLICATE MAKE_DDHRESULT(583)
#define DDERR_NOTLOCKED MAKE_DDHRESULT(584)
#define DDERR_CANTCREATEDC MAKE_DDHRESULT(585)
#define DDERR_NODC MAKE_DDHRESULT(586)
#define DDERR_WRONGMODE MAKE_DDHRESULT(587)
#define DDERR_IMPLICITLYCREATED MAKE_DDHRESULT(588)
#define DDERR_NOTPALETTIZED MAKE_DDHRESULT(589)
#define DDERR_UNSUPPORTEDMODE MAKE_DDHRESULT(590)
#define DDERR_INVALIDSURFACETYPE MAKE_DDHRESULT(592)
#define DDERR_DCALREADYCREATED MAKE_DDHRESULT(620)
#define DDERR_CANTPAGELOCK MAKE_DDHRESULT(640)
#define DDERR_CANTPAGEUNLOCK MAKE_DDHRESULT(660)
#define DDERR_NOTPAGELOCKED MAKE_DDHRESULT(680)
#define DDERR_NOTINITIALIZED ((HRESULT)0x800401F0L)

/* The interfaces. */

#undef INTERFACE
#define INTERFACE IDirectDraw
DECLARE_INTERFACE_(IDirectDraw, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Compact)(THIS) PURE;
  STDMETHOD(CreateClipper)(THIS_ DWORD, LPDIRECTDRAWCLIPPER FAR *, IUnknown FAR *) PURE;
  STDMETHOD(CreatePalette)(THIS_ DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE FAR *, IUnknown FAR *)
      PURE;
  STDMETHOD(CreateSurface)(THIS_ LPDDSURFACEDESC, LPDIRECTDRAWSURFACE FAR *, IUnknown FAR *) PURE;
  STDMETHOD(DuplicateSurface)(THIS_ LPDIRECTDRAWSURFACE, LPDIRECTDRAWSURFACE FAR *) PURE;
  STDMETHOD(EnumDisplayModes)(THIS_ DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMMODESCALLBACK) PURE;
  STDMETHOD(EnumSurfaces)(THIS_ DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMSURFACESCALLBACK) PURE;
  STDMETHOD(FlipToGDISurface)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDDCAPS, LPDDCAPS) PURE;
  STDMETHOD(GetDisplayMode)(THIS_ LPDDSURFACEDESC) PURE;
  STDMETHOD(GetFourCCCodes)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetGDISurface)(THIS_ LPDIRECTDRAWSURFACE FAR *) PURE;
  STDMETHOD(GetMonitorFrequency)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetScanLine)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetVerticalBlankStatus)(THIS_ LPBOOL) PURE;
  STDMETHOD(Initialize)(THIS_ GUID FAR *) PURE;
  STDMETHOD(RestoreDisplayMode)(THIS) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(SetDisplayMode)(THIS_ DWORD, DWORD, DWORD) PURE;
  STDMETHOD(WaitForVerticalBlank)(THIS_ DWORD, HANDLE) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectDraw2
DECLARE_INTERFACE_(IDirectDraw2, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Compact)(THIS) PURE;
  STDMETHOD(CreateClipper)(THIS_ DWORD, LPDIRECTDRAWCLIPPER FAR *, IUnknown FAR *) PURE;
  STDMETHOD(CreatePalette)(THIS_ DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE FAR *, IUnknown FAR *)
      PURE;
  STDMETHOD(CreateSurface)(THIS_ LPDDSURFACEDESC, LPDIRECTDRAWSURFACE FAR *, IUnknown FAR *) PURE;
  STDMETHOD(DuplicateSurface)(THIS_ LPDIRECTDRAWSURFACE, LPDIRECTDRAWSURFACE FAR *) PURE;
  STDMETHOD(EnumDisplayModes)(THIS_ DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMMODESCALLBACK) PURE;
  STDMETHOD(EnumSurfaces)(THIS_ DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMSURFACESCALLBACK) PURE;
  STDMETHOD(FlipToGDISurface)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDDCAPS, LPDDCAPS) PURE;
  STDMETHOD(GetDisplayMode)(THIS_ LPDDSURFACEDESC) PURE;
  STDMETHOD(GetFourCCCodes)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetGDISurface)(THIS_ LPDIRECTDRAWSURFACE FAR *) PURE;
  STDMETHOD(GetMonitorFrequency)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetScanLine)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetVerticalBlankStatus)(THIS_ LPBOOL) PURE;
  STDMETHOD(Initialize)(THIS_ GUID FAR *) PURE;
  STDMETHOD(RestoreDisplayMode)(THIS) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(SetDisplayMode)(THIS_ DWORD, DWORD, DWORD, DWORD, DWORD) PURE;
  STDMETHOD(WaitForVerticalBlank)(THIS_ DWORD, HANDLE) PURE;
  STDMETHOD(GetAvailableVidMem)(THIS_ LPDDSCAPS, LPDWORD, LPDWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectDrawPalette
DECLARE_INTERFACE_(IDirectDrawPalette, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetEntries)(THIS_ DWORD, DWORD, DWORD, LPPALETTEENTRY) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTDRAW, DWORD, LPPALETTEENTRY) PURE;
  STDMETHOD(SetEntries)(THIS_ DWORD, DWORD, DWORD, LPPALETTEENTRY) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectDrawClipper
DECLARE_INTERFACE_(IDirectDrawClipper, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetClipList)(THIS_ LPRECT, LPRGNDATA, LPDWORD) PURE;
  STDMETHOD(GetHWnd)(THIS_ HWND FAR *) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTDRAW, DWORD) PURE;
  STDMETHOD(IsClipListChanged)(THIS_ BOOL FAR *) PURE;
  STDMETHOD(SetClipList)(THIS_ LPRGNDATA, DWORD) PURE;
  STDMETHOD(SetHWnd)(THIS_ DWORD, HWND) PURE;
};

/* The methods of IDirectDrawSurface, with S the type of a surface
 * argument. IDirectDrawSurface2 and 3 add methods after these. */
#define SGFX_DDS_METHODS(S)                                                                        \
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;                          \
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;                                                            \
  STDMETHOD_(ULONG, Release)(THIS) PURE;                                                           \
  STDMETHOD(AddAttachedSurface)(THIS_ S) PURE;                                                     \
  STDMETHOD(AddOverlayDirtyRect)(THIS_ LPRECT) PURE;                                               \
  STDMETHOD(Blt)(THIS_ LPRECT, S, LPRECT, DWORD, LPDDBLTFX) PURE;                                  \
  STDMETHOD(BltBatch)(THIS_ LPDDBLTBATCH, DWORD, DWORD) PURE;                                      \
  STDMETHOD(BltFast)(THIS_ DWORD, DWORD, S, LPRECT, DWORD) PURE;                                   \
  STDMETHOD(DeleteAttachedSurface)(THIS_ DWORD, S) PURE;                                           \
  STDMETHOD(EnumAttachedSurfaces)(THIS_ LPVOID, LPDDENUMSURFACESCALLBACK) PURE;                    \
  STDMETHOD(EnumOverlayZOrders)(THIS_ DWORD, LPVOID, LPDDENUMSURFACESCALLBACK) PURE;               \
  STDMETHOD(Flip)(THIS_ S, DWORD) PURE;                                                            \
  STDMETHOD(GetAttachedSurface)(THIS_ LPDDSCAPS, S FAR *) PURE;                                    \
  STDMETHOD(GetBltStatus)(THIS_ DWORD) PURE;                                                       \
  STDMETHOD(GetCaps)(THIS_ LPDDSCAPS) PURE;                                                        \
  STDMETHOD(GetClipper)(THIS_ LPDIRECTDRAWCLIPPER FAR *) PURE;                                     \
  STDMETHOD(GetColorKey)(THIS_ DWORD, LPDDCOLORKEY) PURE;                                          \
  STDMETHOD(GetDC)(THIS_ HDC FAR *) PURE;                                                          \
  STDMETHOD(GetFlipStatus)(THIS_ DWORD) PURE;                                                      \
  STDMETHOD(GetOverlayPosition)(THIS_ LPLONG, LPLONG) PURE;                                        \
  STDMETHOD(GetPalette)(THIS_ LPDIRECTDRAWPALETTE FAR *) PURE;                                     \
  STDMETHOD(GetPixelFormat)(THIS_ LPDDPIXELFORMAT) PURE;                                           \
  STDMETHOD(GetSurfaceDesc)(THIS_ LPDDSURFACEDESC) PURE;                                           \
  STDMETHOD(Initialize)(THIS_ LPDIRECTDRAW, LPDDSURFACEDESC) PURE;                                 \
  STDMETHOD(IsLost)(THIS) PURE;                                                                    \
  STDMETHOD(Lock)(THIS_ LPRECT, LPDDSURFACEDESC, DWORD, HANDLE) PURE;                              \
  STDMETHOD(ReleaseDC)(THIS_ HDC) PURE;                                                            \
  STDMETHOD(Restore)(THIS) PURE;                                                                   \
  STDMETHOD(SetClipper)(THIS_ LPDIRECTDRAWCLIPPER) PURE;                                           \
  STDMETHOD(SetColorKey)(THIS_ DWORD, LPDDCOLORKEY) PURE;                                          \
  STDMETHOD(SetOverlayPosition)(THIS_ LONG, LONG) PURE;                                            \
  STDMETHOD(SetPalette)(THIS_ LPDIRECTDRAWPALETTE) PURE;                                           \
  STDMETHOD(Unlock)(THIS_ LPVOID) PURE;                                                            \
  STDMETHOD(UpdateOverlay)(THIS_ LPRECT, S, LPRECT, DWORD, LPDDOVERLAYFX) PURE;                    \
  STDMETHOD(UpdateOverlayDisplay)(THIS_ DWORD) PURE;                                               \
  STDMETHOD(UpdateOverlayZOrder)(THIS_ DWORD, S) PURE

#undef INTERFACE
#define INTERFACE IDirectDrawSurface
DECLARE_INTERFACE_(IDirectDrawSurface, IUnknown) {
  SGFX_DDS_METHODS(LPDIRECTDRAWSURFACE);
};

#undef INTERFACE
#define INTERFACE IDirectDrawSurface2
DECLARE_INTERFACE_(IDirectDrawSurface2, IUnknown) {
  SGFX_DDS_METHODS(LPDIRECTDRAWSURFACE2);
  STDMETHOD(GetDDInterface)(THIS_ LPVOID FAR *) PURE;
  STDMETHOD(PageLock)(THIS_ DWORD) PURE;
  STDMETHOD(PageUnlock)(THIS_ DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectDrawSurface3
DECLARE_INTERFACE_(IDirectDrawSurface3, IUnknown) {
  SGFX_DDS_METHODS(LPDIRECTDRAWSURFACE3);
  STDMETHOD(GetDDInterface)(THIS_ LPVOID FAR *) PURE;
  STDMETHOD(PageLock)(THIS_ DWORD) PURE;
  STDMETHOD(PageUnlock)(THIS_ DWORD) PURE;
  STDMETHOD(SetSurfaceDesc)(THIS_ LPDDSURFACEDESC, DWORD) PURE;
};
#undef INTERFACE

/* The C macros for the methods. */
#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectDraw_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectDraw_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectDraw_Release(p) (p)->lpVtbl->Release(p)
#define IDirectDraw_CreateClipper(p, a, b, c) (p)->lpVtbl->CreateClipper(p, a, b, c)
#define IDirectDraw_CreatePalette(p, a, b, c, d) (p)->lpVtbl->CreatePalette(p, a, b, c, d)
#define IDirectDraw_CreateSurface(p, a, b, c) (p)->lpVtbl->CreateSurface(p, a, b, c)
#define IDirectDraw_EnumDisplayModes(p, a, b, c, d) (p)->lpVtbl->EnumDisplayModes(p, a, b, c, d)
#define IDirectDraw_GetCaps(p, a, b) (p)->lpVtbl->GetCaps(p, a, b)
#define IDirectDraw_GetDisplayMode(p, a) (p)->lpVtbl->GetDisplayMode(p, a)
#define IDirectDraw_RestoreDisplayMode(p) (p)->lpVtbl->RestoreDisplayMode(p)
#define IDirectDraw_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectDraw_SetDisplayMode(p, a, b, c) (p)->lpVtbl->SetDisplayMode(p, a, b, c)
#define IDirectDraw_WaitForVerticalBlank(p, a, b) (p)->lpVtbl->WaitForVerticalBlank(p, a, b)
#define IDirectDraw2_SetDisplayMode(p, a, b, c, d, e) (p)->lpVtbl->SetDisplayMode(p, a, b, c, d, e)
#define IDirectDraw2_Release(p) (p)->lpVtbl->Release(p)
#define IDirectDrawSurface_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectDrawSurface_Release(p) (p)->lpVtbl->Release(p)
#define IDirectDrawSurface_Blt(p, a, b, c, d, e) (p)->lpVtbl->Blt(p, a, b, c, d, e)
#define IDirectDrawSurface_BltFast(p, a, b, c, d, e) (p)->lpVtbl->BltFast(p, a, b, c, d, e)
#define IDirectDrawSurface_Flip(p, a, b) (p)->lpVtbl->Flip(p, a, b)
#define IDirectDrawSurface_GetAttachedSurface(p, a, b) (p)->lpVtbl->GetAttachedSurface(p, a, b)
#define IDirectDrawSurface_GetSurfaceDesc(p, a) (p)->lpVtbl->GetSurfaceDesc(p, a)
#define IDirectDrawSurface_IsLost(p) (p)->lpVtbl->IsLost(p)
#define IDirectDrawSurface_Lock(p, a, b, c, d) (p)->lpVtbl->Lock(p, a, b, c, d)
#define IDirectDrawSurface_Restore(p) (p)->lpVtbl->Restore(p)
#define IDirectDrawSurface_SetClipper(p, a) (p)->lpVtbl->SetClipper(p, a)
#define IDirectDrawSurface_SetColorKey(p, a, b) (p)->lpVtbl->SetColorKey(p, a, b)
#define IDirectDrawSurface_SetPalette(p, a) (p)->lpVtbl->SetPalette(p, a)
#define IDirectDrawSurface_Unlock(p, a) (p)->lpVtbl->Unlock(p, a)
#define IDirectDrawPalette_Release(p) (p)->lpVtbl->Release(p)
#define IDirectDrawPalette_GetEntries(p, a, b, c, d) (p)->lpVtbl->GetEntries(p, a, b, c, d)
#define IDirectDrawPalette_SetEntries(p, a, b, c, d) (p)->lpVtbl->SetEntries(p, a, b, c, d)
#define IDirectDrawClipper_Release(p) (p)->lpVtbl->Release(p)
#define IDirectDrawClipper_SetHWnd(p, a, b) (p)->lpVtbl->SetHWnd(p, a, b)
#endif

/* The functions of the library. */

/* Makes a DirectDraw object. lpGUID must be NULL (the display). Gives
 * DD_OK on success. */
HRESULT WINAPI DirectDrawCreate(GUID FAR *lpGUID, LPDIRECTDRAW FAR *lplpDD, IUnknown FAR *pUnkOuter);

/* Calls lpCallback one time for the one display of softgfx. */
HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA lpCallback, LPVOID lpContext);
#define DirectDrawEnumerate DirectDrawEnumerateA

/* Makes a clipper that no DirectDraw object owns. */
HRESULT WINAPI DirectDrawCreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper,
                                       IUnknown FAR *pUnkOuter);

#ifdef __cplusplus
}
#endif

#endif /* __DDRAW_INCLUDED__ */
