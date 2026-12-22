#!/usr/bin/env python3
"""gen-d3d8.py - writes include/d3d8.h from the interface lists in this
file.

Direct3D 8 has many interfaces, and C programs call each method through
a macro (IDirect3DDevice8_Present). This script writes the interface
declarations and the macros, so that they agree.

Run it from the root of softgfx:  python3 tools/gen-d3d8.py

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comgen  # noqa: E402

# The interface types that a method can refer to before their
# declaration.
IFACES = r"IDirect3D\w*8"

D3D8 = comgen.UNKNOWN + [
    "HRESULT RegisterSoftwareDevice(void *pInitializeFunction)",
    "UINT GetAdapterCount()",
    "HRESULT GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER8 *pIdentifier)",
    "UINT GetAdapterModeCount(UINT Adapter)",
    "HRESULT EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE *pMode)",
    "HRESULT GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE *pMode)",
    "HRESULT CheckDeviceType(UINT Adapter, D3DDEVTYPE CheckType, D3DFORMAT DisplayFormat, "
    "D3DFORMAT BackBufferFormat, BOOL Windowed)",
    "HRESULT CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, "
    "DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat)",
    "HRESULT CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DeviceType, "
    "D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType)",
    "HRESULT CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, "
    "D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat)",
    "HRESULT GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS8 *pCaps)",
    "HMONITOR GetAdapterMonitor(UINT Adapter)",
    "HRESULT CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, "
    "DWORD BehaviorFlags, D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "IDirect3DDevice8 **ppReturnedDeviceInterface)",
]

DEVICE8 = comgen.UNKNOWN + [
    "HRESULT TestCooperativeLevel()",
    "UINT GetAvailableTextureMem()",
    "HRESULT ResourceManagerDiscardBytes(DWORD Bytes)",
    "HRESULT GetDirect3D(IDirect3D8 **ppD3D8)",
    "HRESULT GetDeviceCaps(D3DCAPS8 *pCaps)",
    "HRESULT GetDisplayMode(D3DDISPLAYMODE *pMode)",
    "HRESULT GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters)",
    "HRESULT SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface8 *pCursorBitmap)",
    "void SetCursorPosition(UINT XScreenSpace, UINT YScreenSpace, DWORD Flags)",
    "BOOL ShowCursor(BOOL bShow)",
    "HRESULT CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "IDirect3DSwapChain8 **pSwapChain)",
    "HRESULT Reset(D3DPRESENT_PARAMETERS *pPresentationParameters)",
    "HRESULT Present(CONST RECT *pSourceRect, CONST RECT *pDestRect, HWND hDestWindowOverride, "
    "CONST RGNDATA *pDirtyRegion)",
    "HRESULT GetBackBuffer(UINT BackBuffer, D3DBACKBUFFER_TYPE Type, "
    "IDirect3DSurface8 **ppBackBuffer)",
    "HRESULT GetRasterStatus(D3DRASTER_STATUS *pRasterStatus)",
    "void SetGammaRamp(DWORD Flags, CONST D3DGAMMARAMP *pRamp)",
    "void GetGammaRamp(D3DGAMMARAMP *pRamp)",
    "HRESULT CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, "
    "D3DPOOL Pool, IDirect3DTexture8 **ppTexture)",
    "HRESULT CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, "
    "D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture8 **ppVolumeTexture)",
    "HRESULT CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, "
    "D3DPOOL Pool, IDirect3DCubeTexture8 **ppCubeTexture)",
    "HRESULT CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, "
    "IDirect3DVertexBuffer8 **ppVertexBuffer)",
    "HRESULT CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, "
    "IDirect3DIndexBuffer8 **ppIndexBuffer)",
    "HRESULT CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, BOOL Lockable, IDirect3DSurface8 **ppSurface)",
    "HRESULT CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, IDirect3DSurface8 **ppSurface)",
    "HRESULT CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format, "
    "IDirect3DSurface8 **ppSurface)",
    "HRESULT CopyRects(IDirect3DSurface8 *pSourceSurface, CONST RECT *pSourceRectsArray, "
    "UINT cRects, IDirect3DSurface8 *pDestinationSurface, CONST POINT *pDestPointsArray)",
    "HRESULT UpdateTexture(IDirect3DBaseTexture8 *pSourceTexture, "
    "IDirect3DBaseTexture8 *pDestinationTexture)",
    "HRESULT GetFrontBuffer(IDirect3DSurface8 *pDestSurface)",
    "HRESULT SetRenderTarget(IDirect3DSurface8 *pRenderTarget, IDirect3DSurface8 *pNewZStencil)",
    "HRESULT GetRenderTarget(IDirect3DSurface8 **ppRenderTarget)",
    "HRESULT GetDepthStencilSurface(IDirect3DSurface8 **ppZStencilSurface)",
    "HRESULT BeginScene()",
    "HRESULT EndScene()",
    "HRESULT Clear(DWORD Count, CONST D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, "
    "DWORD Stencil)",
    "HRESULT SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix)",
    "HRESULT GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix)",
    "HRESULT MultiplyTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix)",
    "HRESULT SetViewport(CONST D3DVIEWPORT8 *pViewport)",
    "HRESULT GetViewport(D3DVIEWPORT8 *pViewport)",
    "HRESULT SetMaterial(CONST D3DMATERIAL8 *pMaterial)",
    "HRESULT GetMaterial(D3DMATERIAL8 *pMaterial)",
    "HRESULT SetLight(DWORD Index, CONST D3DLIGHT8 *pLight)",
    "HRESULT GetLight(DWORD Index, D3DLIGHT8 *pLight)",
    "HRESULT LightEnable(DWORD Index, BOOL Enable)",
    "HRESULT GetLightEnable(DWORD Index, BOOL *pEnable)",
    "HRESULT SetClipPlane(DWORD Index, CONST float *pPlane)",
    "HRESULT GetClipPlane(DWORD Index, float *pPlane)",
    "HRESULT SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)",
    "HRESULT GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue)",
    "HRESULT BeginStateBlock()",
    "HRESULT EndStateBlock(DWORD *pToken)",
    "HRESULT ApplyStateBlock(DWORD Token)",
    "HRESULT CaptureStateBlock(DWORD Token)",
    "HRESULT DeleteStateBlock(DWORD Token)",
    "HRESULT CreateStateBlock(D3DSTATEBLOCKTYPE Type, DWORD *pToken)",
    "HRESULT SetClipStatus(CONST D3DCLIPSTATUS8 *pClipStatus)",
    "HRESULT GetClipStatus(D3DCLIPSTATUS8 *pClipStatus)",
    "HRESULT GetTexture(DWORD Stage, IDirect3DBaseTexture8 **ppTexture)",
    "HRESULT SetTexture(DWORD Stage, IDirect3DBaseTexture8 *pTexture)",
    "HRESULT GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD *pValue)",
    "HRESULT SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value)",
    "HRESULT ValidateDevice(DWORD *pNumPasses)",
    "HRESULT GetInfo(DWORD DevInfoID, void *pDevInfoStruct, DWORD DevInfoStructSize)",
    "HRESULT SetPaletteEntries(UINT PaletteNumber, CONST PALETTEENTRY *pEntries)",
    "HRESULT GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries)",
    "HRESULT SetCurrentTexturePalette(UINT PaletteNumber)",
    "HRESULT GetCurrentTexturePalette(UINT *PaletteNumber)",
    "HRESULT DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)",
    "HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT minIndex, "
    "UINT NumVertices, UINT startIndex, UINT primCount)",
    "HRESULT DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, "
    "CONST void *pVertexStreamZeroData, UINT VertexStreamZeroStride)",
    "HRESULT DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, "
    "UINT NumVertexIndices, UINT PrimitiveCount, CONST void *pIndexData, "
    "D3DFORMAT IndexDataFormat, CONST void *pVertexStreamZeroData, UINT VertexStreamZeroStride)",
    "HRESULT ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, "
    "IDirect3DVertexBuffer8 *pDestBuffer, DWORD Flags)",
    "HRESULT CreateVertexShader(CONST DWORD *pDeclaration, CONST DWORD *pFunction, "
    "DWORD *pHandle, DWORD Usage)",
    "HRESULT SetVertexShader(DWORD Handle)",
    "HRESULT GetVertexShader(DWORD *pHandle)",
    "HRESULT DeleteVertexShader(DWORD Handle)",
    "HRESULT SetVertexShaderConstant(DWORD Register, CONST void *pConstantData, "
    "DWORD ConstantCount)",
    "HRESULT GetVertexShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount)",
    "HRESULT GetVertexShaderDeclaration(DWORD Handle, void *pData, DWORD *pSizeOfData)",
    "HRESULT GetVertexShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData)",
    "HRESULT SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 *pStreamData, UINT Stride)",
    "HRESULT GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 **ppStreamData, "
    "UINT *pStride)",
    "HRESULT SetIndices(IDirect3DIndexBuffer8 *pIndexData, UINT BaseVertexIndex)",
    "HRESULT GetIndices(IDirect3DIndexBuffer8 **ppIndexData, UINT *pBaseVertexIndex)",
    "HRESULT CreatePixelShader(CONST DWORD *pFunction, DWORD *pHandle)",
    "HRESULT SetPixelShader(DWORD Handle)",
    "HRESULT GetPixelShader(DWORD *pHandle)",
    "HRESULT DeletePixelShader(DWORD Handle)",
    "HRESULT SetPixelShaderConstant(DWORD Register, CONST void *pConstantData, "
    "DWORD ConstantCount)",
    "HRESULT GetPixelShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount)",
    "HRESULT GetPixelShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData)",
    "HRESULT DrawRectPatch(UINT Handle, CONST float *pNumSegs, "
    "CONST D3DRECTPATCH_INFO *pRectPatchInfo)",
    "HRESULT DrawTriPatch(UINT Handle, CONST float *pNumSegs, "
    "CONST D3DTRIPATCH_INFO *pTriPatchInfo)",
    "HRESULT DeletePatch(UINT Handle)",
]

SWAPCHAIN8 = comgen.UNKNOWN + [
    "HRESULT Present(CONST RECT *pSourceRect, CONST RECT *pDestRect, HWND hDestWindowOverride, "
    "CONST RGNDATA *pDirtyRegion)",
    "HRESULT GetBackBuffer(UINT BackBuffer, D3DBACKBUFFER_TYPE Type, "
    "IDirect3DSurface8 **ppBackBuffer)",
]

# The methods that a resource, a surface and a volume share.
PRIVATE = [
    "HRESULT GetDevice(IDirect3DDevice8 **ppDevice)",
    "HRESULT SetPrivateData(REFGUID refguid, CONST void *pData, DWORD SizeOfData, DWORD Flags)",
    "HRESULT GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData)",
    "HRESULT FreePrivateData(REFGUID refguid)",
]

RESOURCE8 = comgen.UNKNOWN + PRIVATE + [
    "DWORD SetPriority(DWORD PriorityNew)",
    "DWORD GetPriority()",
    "void PreLoad()",
    "D3DRESOURCETYPE GetType()",
]

BASETEXTURE8 = RESOURCE8 + [
    "DWORD SetLOD(DWORD LODNew)",
    "DWORD GetLOD()",
    "DWORD GetLevelCount()",
]

TEXTURE8 = BASETEXTURE8 + [
    "HRESULT GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc)",
    "HRESULT GetSurfaceLevel(UINT Level, IDirect3DSurface8 **ppSurfaceLevel)",
    "HRESULT LockRect(UINT Level, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect(UINT Level)",
    "HRESULT AddDirtyRect(CONST RECT *pDirtyRect)",
]

VOLUMETEXTURE8 = BASETEXTURE8 + [
    "HRESULT GetLevelDesc(UINT Level, D3DVOLUME_DESC *pDesc)",
    "HRESULT GetVolumeLevel(UINT Level, IDirect3DVolume8 **ppVolumeLevel)",
    "HRESULT LockBox(UINT Level, D3DLOCKED_BOX *pLockedVolume, CONST D3DBOX *pBox, DWORD Flags)",
    "HRESULT UnlockBox(UINT Level)",
    "HRESULT AddDirtyBox(CONST D3DBOX *pDirtyBox)",
]

CUBETEXTURE8 = BASETEXTURE8 + [
    "HRESULT GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc)",
    "HRESULT GetCubeMapSurface(D3DCUBEMAP_FACES FaceType, UINT Level, "
    "IDirect3DSurface8 **ppCubeMapSurface)",
    "HRESULT LockRect(D3DCUBEMAP_FACES FaceType, UINT Level, D3DLOCKED_RECT *pLockedRect, "
    "CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect(D3DCUBEMAP_FACES FaceType, UINT Level)",
    "HRESULT AddDirtyRect(D3DCUBEMAP_FACES FaceType, CONST RECT *pDirtyRect)",
]

VERTEXBUFFER8 = RESOURCE8 + [
    "HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, BYTE **ppbData, DWORD Flags)",
    "HRESULT Unlock()",
    "HRESULT GetDesc(D3DVERTEXBUFFER_DESC *pDesc)",
]

INDEXBUFFER8 = RESOURCE8 + [
    "HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, BYTE **ppbData, DWORD Flags)",
    "HRESULT Unlock()",
    "HRESULT GetDesc(D3DINDEXBUFFER_DESC *pDesc)",
]

SURFACE8 = comgen.UNKNOWN + PRIVATE + [
    "HRESULT GetContainer(REFIID riid, void **ppContainer)",
    "HRESULT GetDesc(D3DSURFACE_DESC *pDesc)",
    "HRESULT LockRect(D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect()",
]

VOLUME8 = comgen.UNKNOWN + PRIVATE + [
    "HRESULT GetContainer(REFIID riid, void **ppContainer)",
    "HRESULT GetDesc(D3DVOLUME_DESC *pDesc)",
    "HRESULT LockBox(D3DLOCKED_BOX *pLockedVolume, CONST D3DBOX *pBox, DWORD Flags)",
    "HRESULT UnlockBox()",
]

# The interfaces in the order of the header: the name, the parent, the
# methods and the IID.
INTERFACES = [
    ("IDirect3D8", "IUnknown", D3D8, "1DD9E8DA-1C77-4D40-B0CF-98FEFDFF9512"),
    ("IDirect3DDevice8", "IUnknown", DEVICE8, "7385E5DF-8FE8-41D5-86B6-D7B48547B6CF"),
    ("IDirect3DSwapChain8", "IUnknown", SWAPCHAIN8, "928C088B-76B9-4C6B-A536-A590853876CD"),
    ("IDirect3DResource8", "IUnknown", RESOURCE8, "1B36BB7B-09B7-410A-B445-7D1430D7B33F"),
    ("IDirect3DBaseTexture8", "IDirect3DResource8", BASETEXTURE8,
     "B4211CFA-51B9-4A9F-AB78-DB99B2BB678E"),
    ("IDirect3DTexture8", "IDirect3DBaseTexture8", TEXTURE8,
     "E4CDD575-2866-4F01-B12E-7EECE1EC9358"),
    ("IDirect3DVolumeTexture8", "IDirect3DBaseTexture8", VOLUMETEXTURE8,
     "4B8AAAFA-140F-42BA-9131-597EAFAA2EAD"),
    ("IDirect3DCubeTexture8", "IDirect3DBaseTexture8", CUBETEXTURE8,
     "3EE5B968-2ACA-4C34-8BB5-7E0C3D19B750"),
    ("IDirect3DVertexBuffer8", "IDirect3DResource8", VERTEXBUFFER8,
     "8AEEEAC7-05F9-44D4-B591-000B0DF1CB95"),
    ("IDirect3DIndexBuffer8", "IDirect3DResource8", INDEXBUFFER8,
     "0E689C9A-053D-44A0-9D92-DB0E3D750F86"),
    ("IDirect3DSurface8", "IUnknown", SURFACE8, "B96EEBCA-B326-4EA5-882F-2FF5BAE021DD"),
    ("IDirect3DVolume8", "IUnknown", VOLUME8, "BD7349F5-14F1-42E4-9C79-972380DB40C0"),
]

HEAD = """/* d3d8.h - Direct3D 8, for clang-retro softgfx.
 *
 * Written for softgfx from the published Direct3D 8 API reference.
 * tools/gen-d3d8.py writes this file: change the script, not the file.
 *
 * Get IDirect3D8 from Direct3DCreate8(D3D_SDK_VERSION).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _D3D8_H_
#define _D3D8_H_

#ifndef DIRECT3D_VERSION
#define DIRECT3D_VERSION 0x0800
#endif

#include "sgfx_win.h"
#include "d3d8types.h"
#include "d3d8caps.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The version that Direct3DCreate8 accepts. */
#define D3D_SDK_VERSION 220

/* RGNDATA and HMONITOR, which Win32 has in <windows.h>. */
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
#ifndef SGFX_HMONITOR_DEFINED
#define SGFX_HMONITOR_DEFINED
typedef void *HMONITOR;
#endif
#endif

#ifndef CONST
#define CONST const
#endif
"""

TAIL = """
/* The flags of CreateDevice. */
#define D3DCREATE_FPU_PRESERVE 0x00000002L
#define D3DCREATE_MULTITHREADED 0x00000004L
#define D3DCREATE_PUREDEVICE 0x00000010L
#define D3DCREATE_SOFTWARE_VERTEXPROCESSING 0x00000020L
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x00000040L
#define D3DCREATE_MIXED_VERTEXPROCESSING 0x00000080L

/* The adapters. */
#define D3DADAPTER_DEFAULT 0
#define D3DENUM_NO_WHQL_LEVEL 0x00000002L
#define D3DPRESENT_BACK_BUFFERS_MAX 3L

/* The flags of SetGammaRamp. */
#define D3DSGR_NO_CALIBRATION 0x00000000L
#define D3DSGR_CALIBRATE 0x00000001L

/* The flag of SetCursorPosition. */
#define D3DCURSOR_IMMEDIATE_UPDATE 0x00000001L

/* The flag of SetPrivateData. */
#define D3DSPD_IUNKNOWN 0x00000001L

/* The value of CheckDepthStencilMatch and the other calls for the
 * current display mode. */
#define D3DCURRENT_DISPLAY_MODE 0x00EFFFFFL

/* The error codes. */
#define _FACD3D 0x876
#define MAKE_D3DHRESULT(code) MAKE_HRESULT(1, _FACD3D, code)
#define D3D_OK S_OK
#define D3DERR_WRONGTEXTUREFORMAT MAKE_D3DHRESULT(2072)
#define D3DERR_UNSUPPORTEDCOLOROPERATION MAKE_D3DHRESULT(2073)
#define D3DERR_UNSUPPORTEDCOLORARG MAKE_D3DHRESULT(2074)
#define D3DERR_UNSUPPORTEDALPHAOPERATION MAKE_D3DHRESULT(2075)
#define D3DERR_UNSUPPORTEDALPHAARG MAKE_D3DHRESULT(2076)
#define D3DERR_TOOMANYOPERATIONS MAKE_D3DHRESULT(2077)
#define D3DERR_CONFLICTINGTEXTUREFILTER MAKE_D3DHRESULT(2078)
#define D3DERR_UNSUPPORTEDFACTORVALUE MAKE_D3DHRESULT(2079)
#define D3DERR_CONFLICTINGRENDERSTATE MAKE_D3DHRESULT(2081)
#define D3DERR_UNSUPPORTEDTEXTUREFILTER MAKE_D3DHRESULT(2082)
#define D3DERR_CONFLICTINGTEXTUREPALETTE MAKE_D3DHRESULT(2086)
#define D3DERR_DRIVERINTERNALERROR MAKE_D3DHRESULT(2087)
#define D3DERR_NOTFOUND MAKE_D3DHRESULT(2150)
#define D3DERR_MOREDATA MAKE_D3DHRESULT(2151)
#define D3DERR_DEVICELOST MAKE_D3DHRESULT(2152)
#define D3DERR_DEVICENOTRESET MAKE_D3DHRESULT(2153)
#define D3DERR_NOTAVAILABLE MAKE_D3DHRESULT(2154)
#define D3DERR_OUTOFVIDEOMEMORY MAKE_D3DHRESULT(380)
#define D3DERR_INVALIDDEVICE MAKE_D3DHRESULT(2155)
#define D3DERR_INVALIDCALL MAKE_D3DHRESULT(2156)
#define D3DERR_DRIVERINVALIDCALL MAKE_D3DHRESULT(2157)

/* Makes the Direct3D 8 object. Gives NULL when SDKVersion is not
 * D3D_SDK_VERSION. */
IDirect3D8 *WINAPI Direct3DCreate8(UINT SDKVersion);

#ifdef __cplusplus
}
#endif

#endif
"""


def write_header():
    """Gives the lines of include/d3d8.h."""
    out = [HEAD, "/* The interface IDs. */"]
    for name, _, _, iid in INTERFACES:
        out.append(comgen.guid("IID_" + name, iid))
    out.append("")
    out += comgen.pointer_types([i[0] for i in INTERFACES])
    for name, parent, methods, _ in INTERFACES:
        out += comgen.declare(name, parent, methods, IFACES)
    out.append("/* The C macros of the methods. */")
    out.append("#if !defined(__cplusplus) || defined(CINTERFACE)")
    for name, _, methods, _ in INTERFACES:
        out += comgen.macros(name, methods)
    out.append("#endif")
    return "\n".join(out) + TAIL


def main():
    """Writes include/d3d8.h."""
    with open("include/d3d8.h", "w") as f:
        f.write(write_header())
    return 0


if __name__ == "__main__":
    sys.exit(main())
