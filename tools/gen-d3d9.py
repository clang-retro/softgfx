#!/usr/bin/env python3
"""gen-d3d9.py - writes include/d3d9.h from the interface lists in this
file.

Direct3D 9 has many interfaces, and C programs call each method through
a macro (IDirect3DDevice9_Present). This script writes the interface
declarations and the macros, so that they agree. It also has the
interfaces of Direct3D 9Ex.

Run it from the root of softgfx:  python3 tools/gen-d3d9.py

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comgen  # noqa: E402

# The interface types that a method can refer to before their
# declaration.
IFACES = r"IDirect3D\w*9\w*"

D3D9 = comgen.UNKNOWN + [
    "HRESULT RegisterSoftwareDevice(void *pInitializeFunction)",
    "UINT GetAdapterCount()",
    "HRESULT GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER9 *pIdentifier)",
    "UINT GetAdapterModeCount(UINT Adapter, D3DFORMAT Format)",
    "HRESULT EnumAdapterModes(UINT Adapter, D3DFORMAT Format, UINT Mode, D3DDISPLAYMODE *pMode)",
    "HRESULT GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE *pMode)",
    "HRESULT CheckDeviceType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, "
    "D3DFORMAT BackBufferFormat, BOOL bWindowed)",
    "HRESULT CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, "
    "DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat)",
    "HRESULT CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DeviceType, "
    "D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType, "
    "DWORD *pQualityLevels)",
    "HRESULT CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, "
    "D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat)",
    "HRESULT CheckDeviceFormatConversion(UINT Adapter, D3DDEVTYPE DeviceType, "
    "D3DFORMAT SourceFormat, D3DFORMAT TargetFormat)",
    "HRESULT GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS9 *pCaps)",
    "HMONITOR GetAdapterMonitor(UINT Adapter)",
    "HRESULT CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, "
    "DWORD BehaviorFlags, D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "IDirect3DDevice9 **ppReturnedDeviceInterface)",
]

D3D9EX = D3D9 + [
    "UINT GetAdapterModeCountEx(UINT Adapter, CONST D3DDISPLAYMODEFILTER *pFilter)",
    "HRESULT EnumAdapterModesEx(UINT Adapter, CONST D3DDISPLAYMODEFILTER *pFilter, UINT Mode, "
    "D3DDISPLAYMODEEX *pMode)",
    "HRESULT GetAdapterDisplayModeEx(UINT Adapter, D3DDISPLAYMODEEX *pMode, "
    "D3DDISPLAYROTATION *pRotation)",
    "HRESULT CreateDeviceEx(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, "
    "DWORD BehaviorFlags, D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "D3DDISPLAYMODEEX *pFullscreenDisplayMode, IDirect3DDevice9Ex **ppReturnedDeviceInterface)",
    "HRESULT GetAdapterLUID(UINT Adapter, LUID *pLUID)",
]

DEVICE9 = comgen.UNKNOWN + [
    "HRESULT TestCooperativeLevel()",
    "UINT GetAvailableTextureMem()",
    "HRESULT EvictManagedResources()",
    "HRESULT GetDirect3D(IDirect3D9 **ppD3D9)",
    "HRESULT GetDeviceCaps(D3DCAPS9 *pCaps)",
    "HRESULT GetDisplayMode(UINT iSwapChain, D3DDISPLAYMODE *pMode)",
    "HRESULT GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters)",
    "HRESULT SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface9 *pCursorBitmap)",
    "void SetCursorPosition(int X, int Y, DWORD Flags)",
    "BOOL ShowCursor(BOOL bShow)",
    "HRESULT CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "IDirect3DSwapChain9 **pSwapChain)",
    "HRESULT GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9 **pSwapChain)",
    "UINT GetNumberOfSwapChains()",
    "HRESULT Reset(D3DPRESENT_PARAMETERS *pPresentationParameters)",
    "HRESULT Present(CONST RECT *pSourceRect, CONST RECT *pDestRect, HWND hDestWindowOverride, "
    "CONST RGNDATA *pDirtyRegion)",
    "HRESULT GetBackBuffer(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, "
    "IDirect3DSurface9 **ppBackBuffer)",
    "HRESULT GetRasterStatus(UINT iSwapChain, D3DRASTER_STATUS *pRasterStatus)",
    "HRESULT SetDialogBoxMode(BOOL bEnableDialogs)",
    "void SetGammaRamp(UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP *pRamp)",
    "void GetGammaRamp(UINT iSwapChain, D3DGAMMARAMP *pRamp)",
    "HRESULT CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, "
    "D3DPOOL Pool, IDirect3DTexture9 **ppTexture, HANDLE *pSharedHandle)",
    "HRESULT CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, "
    "D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture9 **ppVolumeTexture, "
    "HANDLE *pSharedHandle)",
    "HRESULT CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, "
    "D3DPOOL Pool, IDirect3DCubeTexture9 **ppCubeTexture, HANDLE *pSharedHandle)",
    "HRESULT CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, "
    "IDirect3DVertexBuffer9 **ppVertexBuffer, HANDLE *pSharedHandle)",
    "HRESULT CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, "
    "IDirect3DIndexBuffer9 **ppIndexBuffer, HANDLE *pSharedHandle)",
    "HRESULT CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable, "
    "IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle)",
    "HRESULT CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Discard, "
    "IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle)",
    "HRESULT UpdateSurface(IDirect3DSurface9 *pSourceSurface, CONST RECT *pSourceRect, "
    "IDirect3DSurface9 *pDestinationSurface, CONST POINT *pDestPoint)",
    "HRESULT UpdateTexture(IDirect3DBaseTexture9 *pSourceTexture, "
    "IDirect3DBaseTexture9 *pDestinationTexture)",
    "HRESULT GetRenderTargetData(IDirect3DSurface9 *pRenderTarget, IDirect3DSurface9 *pDestSurface)",
    "HRESULT GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9 *pDestSurface)",
    "HRESULT StretchRect(IDirect3DSurface9 *pSourceSurface, CONST RECT *pSourceRect, "
    "IDirect3DSurface9 *pDestSurface, CONST RECT *pDestRect, D3DTEXTUREFILTERTYPE Filter)",
    "HRESULT ColorFill(IDirect3DSurface9 *pSurface, CONST RECT *pRect, D3DCOLOR color)",
    "HRESULT CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, "
    "IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle)",
    "HRESULT SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9 *pRenderTarget)",
    "HRESULT GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9 **ppRenderTarget)",
    "HRESULT SetDepthStencilSurface(IDirect3DSurface9 *pNewZStencil)",
    "HRESULT GetDepthStencilSurface(IDirect3DSurface9 **ppZStencilSurface)",
    "HRESULT BeginScene()",
    "HRESULT EndScene()",
    "HRESULT Clear(DWORD Count, CONST D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, "
    "DWORD Stencil)",
    "HRESULT SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix)",
    "HRESULT GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix)",
    "HRESULT MultiplyTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix)",
    "HRESULT SetViewport(CONST D3DVIEWPORT9 *pViewport)",
    "HRESULT GetViewport(D3DVIEWPORT9 *pViewport)",
    "HRESULT SetMaterial(CONST D3DMATERIAL9 *pMaterial)",
    "HRESULT GetMaterial(D3DMATERIAL9 *pMaterial)",
    "HRESULT SetLight(DWORD Index, CONST D3DLIGHT9 *pLight)",
    "HRESULT GetLight(DWORD Index, D3DLIGHT9 *pLight)",
    "HRESULT LightEnable(DWORD Index, BOOL Enable)",
    "HRESULT GetLightEnable(DWORD Index, BOOL *pEnable)",
    "HRESULT SetClipPlane(DWORD Index, CONST float *pPlane)",
    "HRESULT GetClipPlane(DWORD Index, float *pPlane)",
    "HRESULT SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)",
    "HRESULT GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue)",
    "HRESULT CreateStateBlock(D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9 **ppSB)",
    "HRESULT BeginStateBlock()",
    "HRESULT EndStateBlock(IDirect3DStateBlock9 **ppSB)",
    "HRESULT SetClipStatus(CONST D3DCLIPSTATUS9 *pClipStatus)",
    "HRESULT GetClipStatus(D3DCLIPSTATUS9 *pClipStatus)",
    "HRESULT GetTexture(DWORD Stage, IDirect3DBaseTexture9 **ppTexture)",
    "HRESULT SetTexture(DWORD Stage, IDirect3DBaseTexture9 *pTexture)",
    "HRESULT GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD *pValue)",
    "HRESULT SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value)",
    "HRESULT GetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD *pValue)",
    "HRESULT SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value)",
    "HRESULT ValidateDevice(DWORD *pNumPasses)",
    "HRESULT SetPaletteEntries(UINT PaletteNumber, CONST PALETTEENTRY *pEntries)",
    "HRESULT GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries)",
    "HRESULT SetCurrentTexturePalette(UINT PaletteNumber)",
    "HRESULT GetCurrentTexturePalette(UINT *PaletteNumber)",
    "HRESULT SetScissorRect(CONST RECT *pRect)",
    "HRESULT GetScissorRect(RECT *pRect)",
    "HRESULT SetSoftwareVertexProcessing(BOOL bSoftware)",
    "BOOL GetSoftwareVertexProcessing()",
    "HRESULT SetNPatchMode(float nSegments)",
    "float GetNPatchMode()",
    "HRESULT DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)",
    "HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex, "
    "UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount)",
    "HRESULT DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, "
    "CONST void *pVertexStreamZeroData, UINT VertexStreamZeroStride)",
    "HRESULT DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, "
    "UINT NumVertices, UINT PrimitiveCount, CONST void *pIndexData, D3DFORMAT IndexDataFormat, "
    "CONST void *pVertexStreamZeroData, UINT VertexStreamZeroStride)",
    "HRESULT ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, "
    "IDirect3DVertexBuffer9 *pDestBuffer, IDirect3DVertexDeclaration9 *pVertexDecl, DWORD Flags)",
    "HRESULT CreateVertexDeclaration(CONST D3DVERTEXELEMENT9 *pVertexElements, "
    "IDirect3DVertexDeclaration9 **ppDecl)",
    "HRESULT SetVertexDeclaration(IDirect3DVertexDeclaration9 *pDecl)",
    "HRESULT GetVertexDeclaration(IDirect3DVertexDeclaration9 **ppDecl)",
    "HRESULT SetFVF(DWORD FVF)",
    "HRESULT GetFVF(DWORD *pFVF)",
    "HRESULT CreateVertexShader(CONST DWORD *pFunction, IDirect3DVertexShader9 **ppShader)",
    "HRESULT SetVertexShader(IDirect3DVertexShader9 *pShader)",
    "HRESULT GetVertexShader(IDirect3DVertexShader9 **ppShader)",
    "HRESULT SetVertexShaderConstantF(UINT StartRegister, CONST float *pConstantData, "
    "UINT Vector4fCount)",
    "HRESULT GetVertexShaderConstantF(UINT StartRegister, float *pConstantData, "
    "UINT Vector4fCount)",
    "HRESULT SetVertexShaderConstantI(UINT StartRegister, CONST int *pConstantData, "
    "UINT Vector4iCount)",
    "HRESULT GetVertexShaderConstantI(UINT StartRegister, int *pConstantData, UINT Vector4iCount)",
    "HRESULT SetVertexShaderConstantB(UINT StartRegister, CONST BOOL *pConstantData, "
    "UINT BoolCount)",
    "HRESULT GetVertexShaderConstantB(UINT StartRegister, BOOL *pConstantData, UINT BoolCount)",
    "HRESULT SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9 *pStreamData, "
    "UINT OffsetInBytes, UINT Stride)",
    "HRESULT GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9 **ppStreamData, "
    "UINT *pOffsetInBytes, UINT *pStride)",
    "HRESULT SetStreamSourceFreq(UINT StreamNumber, UINT Setting)",
    "HRESULT GetStreamSourceFreq(UINT StreamNumber, UINT *pSetting)",
    "HRESULT SetIndices(IDirect3DIndexBuffer9 *pIndexData)",
    "HRESULT GetIndices(IDirect3DIndexBuffer9 **ppIndexData)",
    "HRESULT CreatePixelShader(CONST DWORD *pFunction, IDirect3DPixelShader9 **ppShader)",
    "HRESULT SetPixelShader(IDirect3DPixelShader9 *pShader)",
    "HRESULT GetPixelShader(IDirect3DPixelShader9 **ppShader)",
    "HRESULT SetPixelShaderConstantF(UINT StartRegister, CONST float *pConstantData, "
    "UINT Vector4fCount)",
    "HRESULT GetPixelShaderConstantF(UINT StartRegister, float *pConstantData, "
    "UINT Vector4fCount)",
    "HRESULT SetPixelShaderConstantI(UINT StartRegister, CONST int *pConstantData, "
    "UINT Vector4iCount)",
    "HRESULT GetPixelShaderConstantI(UINT StartRegister, int *pConstantData, UINT Vector4iCount)",
    "HRESULT SetPixelShaderConstantB(UINT StartRegister, CONST BOOL *pConstantData, "
    "UINT BoolCount)",
    "HRESULT GetPixelShaderConstantB(UINT StartRegister, BOOL *pConstantData, UINT BoolCount)",
    "HRESULT DrawRectPatch(UINT Handle, CONST float *pNumSegs, "
    "CONST D3DRECTPATCH_INFO *pRectPatchInfo)",
    "HRESULT DrawTriPatch(UINT Handle, CONST float *pNumSegs, "
    "CONST D3DTRIPATCH_INFO *pTriPatchInfo)",
    "HRESULT DeletePatch(UINT Handle)",
    "HRESULT CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9 **ppQuery)",
]

DEVICE9EX = DEVICE9 + [
    "HRESULT SetConvolutionMonoKernel(UINT width, UINT height, float *rows, float *columns)",
    "HRESULT ComposeRects(IDirect3DSurface9 *pSrc, IDirect3DSurface9 *pDst, "
    "IDirect3DVertexBuffer9 *pSrcRectDescs, UINT NumRects, IDirect3DVertexBuffer9 *pDstRectDescs, "
    "D3DCOMPOSERECTSOP Operation, int Xoffset, int Yoffset)",
    "HRESULT PresentEx(CONST RECT *pSourceRect, CONST RECT *pDestRect, HWND hDestWindowOverride, "
    "CONST RGNDATA *pDirtyRegion, DWORD dwFlags)",
    "HRESULT GetGPUThreadPriority(INT *pPriority)",
    "HRESULT SetGPUThreadPriority(INT Priority)",
    "HRESULT WaitForVBlank(UINT iSwapChain)",
    "HRESULT CheckResourceResidency(IDirect3DResource9 **pResourceArray, UINT32 NumResources)",
    "HRESULT SetMaximumFrameLatency(UINT MaxLatency)",
    "HRESULT GetMaximumFrameLatency(UINT *pMaxLatency)",
    "HRESULT CheckDeviceState(HWND hDestinationWindow)",
    "HRESULT CreateRenderTargetEx(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable, "
    "IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle, DWORD Usage)",
    "HRESULT CreateOffscreenPlainSurfaceEx(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DPOOL Pool, IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle, DWORD Usage)",
    "HRESULT CreateDepthStencilSurfaceEx(UINT Width, UINT Height, D3DFORMAT Format, "
    "D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Discard, "
    "IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle, DWORD Usage)",
    "HRESULT ResetEx(D3DPRESENT_PARAMETERS *pPresentationParameters, "
    "D3DDISPLAYMODEEX *pFullscreenDisplayMode)",
    "HRESULT GetDisplayModeEx(UINT iSwapChain, D3DDISPLAYMODEEX *pMode, "
    "D3DDISPLAYROTATION *pRotation)",
]

STATEBLOCK9 = comgen.UNKNOWN + [
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "HRESULT Capture()",
    "HRESULT Apply()",
]

SWAPCHAIN9 = comgen.UNKNOWN + [
    "HRESULT Present(CONST RECT *pSourceRect, CONST RECT *pDestRect, HWND hDestWindowOverride, "
    "CONST RGNDATA *pDirtyRegion, DWORD dwFlags)",
    "HRESULT GetFrontBufferData(IDirect3DSurface9 *pDestSurface)",
    "HRESULT GetBackBuffer(UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, "
    "IDirect3DSurface9 **ppBackBuffer)",
    "HRESULT GetRasterStatus(D3DRASTER_STATUS *pRasterStatus)",
    "HRESULT GetDisplayMode(D3DDISPLAYMODE *pMode)",
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "HRESULT GetPresentParameters(D3DPRESENT_PARAMETERS *pPresentationParameters)",
]

SWAPCHAIN9EX = SWAPCHAIN9 + [
    "HRESULT GetLastPresentCount(UINT *pLastPresentCount)",
    "HRESULT GetPresentStats(D3DPRESENTSTATS *pPresentationStatistics)",
    "HRESULT GetDisplayModeEx(D3DDISPLAYMODEEX *pMode, D3DDISPLAYROTATION *pRotation)",
]

# The methods that a resource, a surface and a volume share.
PRIVATE = [
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "HRESULT SetPrivateData(REFGUID refguid, CONST void *pData, DWORD SizeOfData, DWORD Flags)",
    "HRESULT GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData)",
    "HRESULT FreePrivateData(REFGUID refguid)",
]

RESOURCE9 = comgen.UNKNOWN + PRIVATE + [
    "DWORD SetPriority(DWORD PriorityNew)",
    "DWORD GetPriority()",
    "void PreLoad()",
    "D3DRESOURCETYPE GetType()",
]

VERTEXDECLARATION9 = comgen.UNKNOWN + [
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "HRESULT GetDeclaration(D3DVERTEXELEMENT9 *pElement, UINT *pNumElements)",
]

SHADER9 = comgen.UNKNOWN + [
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "HRESULT GetFunction(void *pData, UINT *pSizeOfData)",
]

BASETEXTURE9 = RESOURCE9 + [
    "DWORD SetLOD(DWORD LODNew)",
    "DWORD GetLOD()",
    "DWORD GetLevelCount()",
    "HRESULT SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType)",
    "D3DTEXTUREFILTERTYPE GetAutoGenFilterType()",
    "void GenerateMipSubLevels()",
]

TEXTURE9 = BASETEXTURE9 + [
    "HRESULT GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc)",
    "HRESULT GetSurfaceLevel(UINT Level, IDirect3DSurface9 **ppSurfaceLevel)",
    "HRESULT LockRect(UINT Level, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect(UINT Level)",
    "HRESULT AddDirtyRect(CONST RECT *pDirtyRect)",
]

VOLUMETEXTURE9 = BASETEXTURE9 + [
    "HRESULT GetLevelDesc(UINT Level, D3DVOLUME_DESC *pDesc)",
    "HRESULT GetVolumeLevel(UINT Level, IDirect3DVolume9 **ppVolumeLevel)",
    "HRESULT LockBox(UINT Level, D3DLOCKED_BOX *pLockedVolume, CONST D3DBOX *pBox, DWORD Flags)",
    "HRESULT UnlockBox(UINT Level)",
    "HRESULT AddDirtyBox(CONST D3DBOX *pDirtyBox)",
]

CUBETEXTURE9 = BASETEXTURE9 + [
    "HRESULT GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc)",
    "HRESULT GetCubeMapSurface(D3DCUBEMAP_FACES FaceType, UINT Level, "
    "IDirect3DSurface9 **ppCubeMapSurface)",
    "HRESULT LockRect(D3DCUBEMAP_FACES FaceType, UINT Level, D3DLOCKED_RECT *pLockedRect, "
    "CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect(D3DCUBEMAP_FACES FaceType, UINT Level)",
    "HRESULT AddDirtyRect(D3DCUBEMAP_FACES FaceType, CONST RECT *pDirtyRect)",
]

VERTEXBUFFER9 = RESOURCE9 + [
    "HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags)",
    "HRESULT Unlock()",
    "HRESULT GetDesc(D3DVERTEXBUFFER_DESC *pDesc)",
]

INDEXBUFFER9 = RESOURCE9 + [
    "HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags)",
    "HRESULT Unlock()",
    "HRESULT GetDesc(D3DINDEXBUFFER_DESC *pDesc)",
]

SURFACE9 = RESOURCE9 + [
    "HRESULT GetContainer(REFIID riid, void **ppContainer)",
    "HRESULT GetDesc(D3DSURFACE_DESC *pDesc)",
    "HRESULT LockRect(D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags)",
    "HRESULT UnlockRect()",
    "HRESULT GetDC(HDC *phdc)",
    "HRESULT ReleaseDC(HDC hdc)",
]

VOLUME9 = comgen.UNKNOWN + PRIVATE + [
    "HRESULT GetContainer(REFIID riid, void **ppContainer)",
    "HRESULT GetDesc(D3DVOLUME_DESC *pDesc)",
    "HRESULT LockBox(D3DLOCKED_BOX *pLockedVolume, CONST D3DBOX *pBox, DWORD Flags)",
    "HRESULT UnlockBox()",
]

QUERY9 = comgen.UNKNOWN + [
    "HRESULT GetDevice(IDirect3DDevice9 **ppDevice)",
    "D3DQUERYTYPE GetType()",
    "DWORD GetDataSize()",
    "HRESULT Issue(DWORD dwIssueFlags)",
    "HRESULT GetData(void *pData, DWORD dwSize, DWORD dwGetDataFlags)",
]

# The interfaces in the order of the header: the name, the parent, the
# methods and the IID.
INTERFACES = [
    ("IDirect3D9", "IUnknown", D3D9, "81BDCBCA-64D4-426D-AE8D-AD0147F4275C"),
    ("IDirect3D9Ex", "IDirect3D9", D3D9EX, "02177241-69FC-400C-8FF1-93A44DF6861D"),
    ("IDirect3DDevice9", "IUnknown", DEVICE9, "D0223B96-BF7A-43FD-92BD-A43B0D82B9EB"),
    ("IDirect3DDevice9Ex", "IDirect3DDevice9", DEVICE9EX, "B18B10CE-2649-405A-870F-95F777D4313A"),
    ("IDirect3DStateBlock9", "IUnknown", STATEBLOCK9, "B07C4FE5-310D-4BA8-A23C-4F0F206F218B"),
    ("IDirect3DSwapChain9", "IUnknown", SWAPCHAIN9, "794950F2-ADFC-458A-905E-10A10B0B503B"),
    ("IDirect3DSwapChain9Ex", "IDirect3DSwapChain9", SWAPCHAIN9EX,
     "91886CAF-1C3D-4D2E-A0AB-3E4C7D8D3303"),
    ("IDirect3DResource9", "IUnknown", RESOURCE9, "05EEC05D-8F7D-4362-B999-D1BAF357C704"),
    ("IDirect3DVertexDeclaration9", "IUnknown", VERTEXDECLARATION9,
     "DD13C59C-36FA-4098-A8FB-C7ED39DC8546"),
    ("IDirect3DVertexShader9", "IUnknown", SHADER9, "EFC5557E-6265-4613-8A94-43857889EB36"),
    ("IDirect3DPixelShader9", "IUnknown", SHADER9, "6D3BDBDC-5B02-4415-B852-CE5E8BCCB289"),
    ("IDirect3DBaseTexture9", "IDirect3DResource9", BASETEXTURE9,
     "580CA87E-1D3C-4D54-991D-B7D3E3C298CE"),
    ("IDirect3DTexture9", "IDirect3DBaseTexture9", TEXTURE9,
     "85C31227-3DE5-4F00-9B3A-F11AC38C18B5"),
    ("IDirect3DVolumeTexture9", "IDirect3DBaseTexture9", VOLUMETEXTURE9,
     "2518526C-E789-4111-A7B9-47EF328D13E6"),
    ("IDirect3DCubeTexture9", "IDirect3DBaseTexture9", CUBETEXTURE9,
     "FFF32F81-D953-473A-9223-93D652ABA93F"),
    ("IDirect3DVertexBuffer9", "IDirect3DResource9", VERTEXBUFFER9,
     "B64BB1B5-FD70-4DF6-BF91-19D0A12455E3"),
    ("IDirect3DIndexBuffer9", "IDirect3DResource9", INDEXBUFFER9,
     "7C9DD65E-D3F7-4529-ACEE-785830ACDE35"),
    ("IDirect3DSurface9", "IDirect3DResource9", SURFACE9, "0CFBAF3A-9FF6-429A-99B3-A2796AF8B89B"),
    ("IDirect3DVolume9", "IUnknown", VOLUME9, "24F416E6-1F67-4AA7-B88E-D33F6F3128A1"),
    ("IDirect3DQuery9", "IUnknown", QUERY9, "D9771460-A695-4F26-BBD3-27B840B541CC"),
]

HEAD = """/* d3d9.h - Direct3D 9 and Direct3D 9Ex, for clang-retro softgfx.
 *
 * Written for softgfx from the published Direct3D 9 API reference.
 * tools/gen-d3d9.py writes this file: change the script, not the file.
 *
 * Get IDirect3D9 from Direct3DCreate9(D3D_SDK_VERSION), or IDirect3D9Ex
 * from Direct3DCreate9Ex.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _D3D9_H_
#define _D3D9_H_

#ifndef DIRECT3D_VERSION
#define DIRECT3D_VERSION 0x0900
#endif

#include "sgfx_win.h"
#include "d3d9types.h"
#include "d3d9caps.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The versions that Direct3DCreate9 accepts: the SDK of Direct3D 9.0c
 * (32) and of Direct3D 9.0b (31). */
#define D3D_SDK_VERSION 32
#define D3D9b_SDK_VERSION 31

/* RGNDATA, HMONITOR and LUID, which Win32 has in <windows.h>. */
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
#ifndef SGFX_LUID_DEFINED
#define SGFX_LUID_DEFINED
#if !defined(_WIN32)
typedef struct _LUID {
  DWORD LowPart;
  LONG HighPart;
} LUID;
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
#define D3DCREATE_DISABLE_DRIVER_MANAGEMENT 0x00000100L
#define D3DCREATE_ADAPTERGROUP_DEVICE 0x00000200L
#define D3DCREATE_DISABLE_DRIVER_MANAGEMENT_EX 0x00000400L
#define D3DCREATE_NOWINDOWCHANGES 0x00000800L
#define D3DCREATE_DISABLE_PSGP_THREADING 0x00002000L
#define D3DCREATE_ENABLE_PRESENTSTATS 0x00004000L
#define D3DCREATE_DISABLE_PRINTSCREEN 0x00008000L
#define D3DCREATE_SCREENSAVER 0x10000000L

/* The adapters. */
#define D3DADAPTER_DEFAULT 0
#define D3DENUM_WHQL_LEVEL 0x00000002L
#define D3DENUM_NO_DRIVERVERSION 0x00000004L
#define D3DPRESENT_BACK_BUFFERS_MAX 3L
#define D3DPRESENT_BACK_BUFFERS_MAX_EX 30L

/* The flags of SetGammaRamp. */
#define D3DSGR_NO_CALIBRATION 0x00000000L
#define D3DSGR_CALIBRATE 0x00000001L

/* The flag of SetCursorPosition. */
#define D3DCURSOR_IMMEDIATE_UPDATE 0x00000001L

/* The flag of SetPrivateData. */
#define D3DSPD_IUNKNOWN 0x00000001L

/* The flags of Present of a swap chain and of PresentEx. */
#define D3DPRESENT_DONOTWAIT 0x00000001L
#define D3DPRESENT_LINEAR_CONTENT 0x00000002L
#define D3DPRESENT_DONOTFLIP 0x00000004L
#define D3DPRESENT_FLIPRESTART 0x00000008L
#define D3DPRESENT_VIDEO_RESTRICT_TO_MONITOR 0x00000010L
#define D3DPRESENT_UPDATEOVERLAYONLY 0x00000020L
#define D3DPRESENT_HIDEOVERLAY 0x00000040L
#define D3DPRESENT_UPDATECOLORKEY 0x00000080L
#define D3DPRESENT_FORCEIMMEDIATE 0x00000100L

/* The error codes and the status codes. */
#define _FACD3D 0x876
#define MAKE_D3DHRESULT(code) MAKE_HRESULT(1, _FACD3D, code)
#define MAKE_D3DSTATUS(code) MAKE_HRESULT(0, _FACD3D, code)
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
#define D3DERR_WASSTILLDRAWING MAKE_D3DHRESULT(540)
#define D3DOK_NOAUTOGEN MAKE_D3DSTATUS(2159)
#define D3DERR_DEVICEREMOVED MAKE_D3DHRESULT(2160)
#define S_NOT_RESIDENT MAKE_D3DSTATUS(2165)
#define S_RESIDENT_IN_SHARED_MEMORY MAKE_D3DSTATUS(2166)
#define S_PRESENT_MODE_CHANGED MAKE_D3DSTATUS(2167)
#define S_PRESENT_OCCLUDED MAKE_D3DSTATUS(2168)
#define D3DERR_DEVICEHUNG MAKE_D3DHRESULT(2164)
#define D3DERR_UNSUPPORTEDOVERLAY MAKE_D3DHRESULT(2171)
#define D3DERR_UNSUPPORTEDOVERLAYFORMAT MAKE_D3DHRESULT(2172)
#define D3DERR_CANNOTPROTECTCONTENT MAKE_D3DHRESULT(2173)
#define D3DERR_UNSUPPORTEDCRYPTO MAKE_D3DHRESULT(2174)
#define D3DERR_PRESENT_STATISTICS_DISJOINT MAKE_D3DHRESULT(2180)

/* Makes the Direct3D 9 object. Gives NULL when SDKVersion is not
 * D3D_SDK_VERSION or D3D9b_SDK_VERSION. */
IDirect3D9 *WINAPI Direct3DCreate9(UINT SDKVersion);
/* Makes the Direct3D 9Ex object. */
HRESULT WINAPI Direct3DCreate9Ex(UINT SDKVersion, IDirect3D9Ex **ppD3D);

#ifdef __cplusplus
}
#endif

#endif
"""


def write_header():
    """Gives the lines of include/d3d9.h."""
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
    """Writes include/d3d9.h."""
    with open("include/d3d9.h", "w") as f:
        f.write(write_header())
    return 0


if __name__ == "__main__":
    sys.exit(main())
