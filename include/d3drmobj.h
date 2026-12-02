/* d3drmobj.h - the object interfaces of Direct3D retained mode of
 * DirectX 3 to 7, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Direct3D retained mode API
 * reference. tools/gen-d3drm.py writes this file: change the script,
 * not this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef _D3DRMOBJ_H_
#define _D3DRMOBJ_H_

#include "d3d.h"
#include "d3drmdef.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The interface IDs. */
DEFINE_GUID(IID_IDirect3DRMObject, 0xEB16CB00, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMVisual, 0xEB16CB04, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMDevice, 0xE9E19280, 0x6E05, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMDevice2, 0x4516EC78, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMDevice3, 0x549F498B, 0xBFEB, 0x11D1, 0x8E, 0xD8, 0x00, 0xA0, 0xC9, 0x67, 0xA4, 0x82);
DEFINE_GUID(IID_IDirect3DRMViewport, 0xEB16CB02, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMViewport2, 0x4A1B1BE6, 0xBFED, 0x11D1, 0x8E, 0xD8, 0x00, 0xA0, 0xC9, 0x67, 0xA4, 0x82);
DEFINE_GUID(IID_IDirect3DRMFrame, 0xEB16CB03, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMFrame2, 0xC3DFBD60, 0x3988, 0x11D0, 0x9E, 0xC2, 0x00, 0x00, 0xC0, 0x29, 0x1A, 0xC3);
DEFINE_GUID(IID_IDirect3DRMFrame3, 0xFF6B7F70, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMMesh, 0xA3A80D01, 0x6E12, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMMeshBuilder, 0xA3A80D02, 0x6E12, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMMeshBuilder2, 0x4516EC77, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMMeshBuilder3, 0xFF6B7F71, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMFace, 0xEB16CB07, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMFace2, 0x4516EC81, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMLight, 0xEB16CB08, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMTexture, 0xEB16CB09, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMTexture2, 0x120F30C0, 0x1629, 0x11D0, 0x94, 0x1C, 0x00, 0x80, 0xC8, 0x0C, 0xFA, 0x7B);
DEFINE_GUID(IID_IDirect3DRMTexture3, 0xFF6B7F73, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMWrap, 0xEB16CB0A, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMMaterial, 0xEB16CB0B, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMMaterial2, 0xFF6B7F75, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMAnimation, 0xEB16CB0D, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMAnimation2, 0xFF6B7F77, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMAnimationSet, 0xEB16CB0E, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMAnimationSet2, 0xFF6B7F79, 0xA40E, 0x11D1, 0x91, 0xF9, 0x00, 0x00, 0xF8, 0x75, 0x8E, 0x66);
DEFINE_GUID(IID_IDirect3DRMUserVisual, 0x59163DE0, 0x6D43, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMShadow, 0xAF359780, 0x6BA3, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMShadow2, 0x86B44E25, 0x9C82, 0x11D1, 0xBB, 0x0B, 0x00, 0xA0, 0xC9, 0x81, 0xA0, 0xA6);
DEFINE_GUID(IID_IDirect3DRMProgressiveMesh, 0x4516EC79, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMClippedVisual, 0x5434E733, 0x6D66, 0x11D1, 0xBB, 0x0B, 0x00, 0x00, 0xF8, 0x75, 0x86, 0x5A);
DEFINE_GUID(IID_IDirect3DRMInterpolator, 0x242F6BC1, 0x3849, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMArray, 0x242F6BC2, 0x3849, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMObjectArray, 0x242F6BC3, 0x3849, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRMDeviceArray, 0xEB16CB0E, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA2);
DEFINE_GUID(IID_IDirect3DRMViewportArray, 0xEB16CB11, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMFrameArray, 0xEB16CB12, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMVisualArray, 0xEB16CB13, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMLightArray, 0xEB16CB14, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMPickedArray, 0xEB16CB16, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMFaceArray, 0xEB16CB17, 0xD271, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRMAnimationArray, 0xD5F1CAE0, 0x4BD7, 0x11D1, 0xB9, 0x74, 0x00, 0x60, 0x08, 0x3E, 0x45, 0xF3);
DEFINE_GUID(IID_IDirect3DRMPicked2Array, 0x4516EC7B, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);

/* The class IDs of IDirect3DRM::CreateObject. */
DEFINE_GUID(CLSID_CDirect3DRM, 0x4516EC41, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMDevice, 0x4FA3568E, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMViewport, 0x4FA3568F, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMFrame, 0x4FA35690, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMMesh, 0x4FA35691, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMMeshBuilder, 0x4FA35692, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMFace, 0x4FA35693, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMLight, 0x4FA35694, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMTexture, 0x4FA35695, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMWrap, 0x4FA35696, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMMaterial, 0x4FA35697, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMAnimation, 0x4FA35698, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMAnimationSet, 0x4FA35699, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMUserVisual, 0x4FA3569A, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMShadow, 0x4FA3569B, 0x623F, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(CLSID_CDirect3DRMViewportInterpolator, 0x0DE9EAA1, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMFrameInterpolator, 0x0DE9EAA2, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMMeshInterpolator, 0x0DE9EAA3, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMLightInterpolator, 0x0DE9EAA6, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMMaterialInterpolator, 0x0DE9EAA7, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMTextureInterpolator, 0x0DE9EAA8, 0x3B84, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMProgressiveMesh, 0x4516EC40, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(CLSID_CDirect3DRMClippedVisual, 0x5434E72D, 0x6D66, 0x11D1, 0xBB, 0x0B, 0x00, 0x00, 0xF8, 0x75, 0x86, 0x5A);

/* The interface types. */
typedef struct IDirect3DRMObject FAR *LPDIRECT3DRMOBJECT;
typedef struct IDirect3DRMVisual FAR *LPDIRECT3DRMVISUAL;
typedef struct IDirect3DRMDevice FAR *LPDIRECT3DRMDEVICE;
typedef struct IDirect3DRMDevice2 FAR *LPDIRECT3DRMDEVICE2;
typedef struct IDirect3DRMDevice3 FAR *LPDIRECT3DRMDEVICE3;
typedef struct IDirect3DRMViewport FAR *LPDIRECT3DRMVIEWPORT;
typedef struct IDirect3DRMViewport2 FAR *LPDIRECT3DRMVIEWPORT2;
typedef struct IDirect3DRMFrame FAR *LPDIRECT3DRMFRAME;
typedef struct IDirect3DRMFrame2 FAR *LPDIRECT3DRMFRAME2;
typedef struct IDirect3DRMFrame3 FAR *LPDIRECT3DRMFRAME3;
typedef struct IDirect3DRMMesh FAR *LPDIRECT3DRMMESH;
typedef struct IDirect3DRMMeshBuilder FAR *LPDIRECT3DRMMESHBUILDER;
typedef struct IDirect3DRMMeshBuilder2 FAR *LPDIRECT3DRMMESHBUILDER2;
typedef struct IDirect3DRMMeshBuilder3 FAR *LPDIRECT3DRMMESHBUILDER3;
typedef struct IDirect3DRMFace FAR *LPDIRECT3DRMFACE;
typedef struct IDirect3DRMFace2 FAR *LPDIRECT3DRMFACE2;
typedef struct IDirect3DRMLight FAR *LPDIRECT3DRMLIGHT;
typedef struct IDirect3DRMTexture FAR *LPDIRECT3DRMTEXTURE;
typedef struct IDirect3DRMTexture2 FAR *LPDIRECT3DRMTEXTURE2;
typedef struct IDirect3DRMTexture3 FAR *LPDIRECT3DRMTEXTURE3;
typedef struct IDirect3DRMWrap FAR *LPDIRECT3DRMWRAP;
typedef struct IDirect3DRMMaterial FAR *LPDIRECT3DRMMATERIAL;
typedef struct IDirect3DRMMaterial2 FAR *LPDIRECT3DRMMATERIAL2;
typedef struct IDirect3DRMAnimation FAR *LPDIRECT3DRMANIMATION;
typedef struct IDirect3DRMAnimation2 FAR *LPDIRECT3DRMANIMATION2;
typedef struct IDirect3DRMAnimationSet FAR *LPDIRECT3DRMANIMATIONSET;
typedef struct IDirect3DRMAnimationSet2 FAR *LPDIRECT3DRMANIMATIONSET2;
typedef struct IDirect3DRMUserVisual FAR *LPDIRECT3DRMUSERVISUAL;
typedef struct IDirect3DRMShadow FAR *LPDIRECT3DRMSHADOW;
typedef struct IDirect3DRMShadow2 FAR *LPDIRECT3DRMSHADOW2;
typedef struct IDirect3DRMProgressiveMesh FAR *LPDIRECT3DRMPROGRESSIVEMESH;
typedef struct IDirect3DRMClippedVisual FAR *LPDIRECT3DRMCLIPPEDVISUAL;
typedef struct IDirect3DRMInterpolator FAR *LPDIRECT3DRMINTERPOLATOR;
typedef struct IDirect3DRMArray FAR *LPDIRECT3DRMARRAY;
typedef struct IDirect3DRMObjectArray FAR *LPDIRECT3DRMOBJECTARRAY;
typedef struct IDirect3DRMDeviceArray FAR *LPDIRECT3DRMDEVICEARRAY;
typedef struct IDirect3DRMViewportArray FAR *LPDIRECT3DRMVIEWPORTARRAY;
typedef struct IDirect3DRMFrameArray FAR *LPDIRECT3DRMFRAMEARRAY;
typedef struct IDirect3DRMVisualArray FAR *LPDIRECT3DRMVISUALARRAY;
typedef struct IDirect3DRMLightArray FAR *LPDIRECT3DRMLIGHTARRAY;
typedef struct IDirect3DRMPickedArray FAR *LPDIRECT3DRMPICKEDARRAY;
typedef struct IDirect3DRMFaceArray FAR *LPDIRECT3DRMFACEARRAY;
typedef struct IDirect3DRMAnimationArray FAR *LPDIRECT3DRMANIMATIONARRAY;
typedef struct IDirect3DRMPicked2Array FAR *LPDIRECT3DRMPICKED2ARRAY;
typedef struct IDirect3DRM FAR *LPDIRECT3DRM;
typedef struct IDirect3DRM2 FAR *LPDIRECT3DRM2;
typedef struct IDirect3DRM3 FAR *LPDIRECT3DRM3;
typedef LPDIRECT3DRMOBJECT FAR *LPLPDIRECT3DRMOBJECT;

/* The callbacks. */
typedef void(CDECL *D3DRMOBJECTCALLBACK)(LPDIRECT3DRMOBJECT obj, LPVOID arg);
typedef void(CDECL *D3DRMFRAMEMOVECALLBACK)(LPDIRECT3DRMFRAME obj, LPVOID arg, D3DVALUE delta);
typedef void(CDECL *D3DRMFRAME3MOVECALLBACK)(LPDIRECT3DRMFRAME3 obj, LPVOID arg, D3DVALUE delta);
typedef void(CDECL *D3DRMUPDATECALLBACK)(LPDIRECT3DRMDEVICE obj, LPVOID arg, int count, LPD3DRECT rects);
typedef void(CDECL *D3DRMDEVICE3UPDATECALLBACK)(LPDIRECT3DRMDEVICE3 obj, LPVOID arg, int count, LPD3DRECT rects);
typedef int(CDECL *D3DRMUSERVISUALCALLBACK)(LPDIRECT3DRMUSERVISUAL obj, LPVOID arg, D3DRMUSERVISUALREASON reason, LPDIRECT3DRMDEVICE dev, LPDIRECT3DRMVIEWPORT view);
typedef HRESULT(CDECL *D3DRMLOADTEXTURECALLBACK)(char FAR *tex_name, void FAR *arg, LPDIRECT3DRMTEXTURE FAR *texture);
typedef HRESULT(CDECL *D3DRMLOADTEXTURE3CALLBACK)(char FAR *tex_name, void FAR *arg, LPDIRECT3DRMTEXTURE3 FAR *texture);
typedef void(CDECL *D3DRMLOADCALLBACK)(LPDIRECT3DRMOBJECT object, REFIID objectguid, LPVOID arg);
typedef HRESULT(CDECL *D3DRMDOWNSAMPLECALLBACK)(LPDIRECT3DRMTEXTURE3 texture, LPVOID arg, LPDIRECTDRAWSURFACE src, LPDIRECTDRAWSURFACE dst);
typedef HRESULT(CDECL *D3DRMVALIDATIONCALLBACK)(LPDIRECT3DRMTEXTURE3 texture, LPVOID arg, DWORD flags, DWORD count, LPRECT rects);

#undef INTERFACE
#define INTERFACE IDirect3DRMObject
DECLARE_INTERFACE_(IDirect3DRMObject, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMObject_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMObject_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMObject_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMObject_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMObject_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMObject_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMObject_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMObject_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMObject_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMObject_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMObject_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMVisual
DECLARE_INTERFACE_(IDirect3DRMVisual, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMVisual_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMVisual_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMVisual_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMVisual_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMVisual_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMVisual_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMVisual_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMVisual_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMVisual_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMVisual_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMVisual_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMDevice
DECLARE_INTERFACE_(IDirect3DRMDevice, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ ULONG width, ULONG height) PURE;
  STDMETHOD(InitFromD3D)(THIS_ LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev) PURE;
  STDMETHOD(InitFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height) PURE;
  STDMETHOD(Update)(THIS) PURE;
  STDMETHOD(AddUpdateCallback)(THIS_ D3DRMUPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteUpdateCallback)(THIS_ D3DRMUPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetBufferCount)(THIS_ DWORD count) PURE;
  STDMETHOD_(DWORD, GetBufferCount)(THIS) PURE;
  STDMETHOD(SetDither)(THIS_ BOOL dither) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetTextureQuality)(THIS_ D3DRMTEXTUREQUALITY quality) PURE;
  STDMETHOD(GetViewports)(THIS_ LPDIRECT3DRMVIEWPORTARRAY FAR *array) PURE;
  STDMETHOD_(BOOL, GetDither)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetHeight)(THIS) PURE;
  STDMETHOD_(DWORD, GetWidth)(THIS) PURE;
  STDMETHOD_(DWORD, GetTrianglesDrawn)(THIS) PURE;
  STDMETHOD_(DWORD, GetWireframeOptions)(THIS) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(D3DCOLORMODEL, GetColorModel)(THIS) PURE;
  STDMETHOD_(D3DRMTEXTUREQUALITY, GetTextureQuality)(THIS) PURE;
  STDMETHOD(GetDirect3DDevice)(THIS_ LPDIRECT3DDEVICE FAR *dev) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMDevice_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMDevice_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMDevice_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMDevice_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMDevice_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMDevice_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMDevice_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMDevice_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMDevice_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMDevice_Init(p, a0, a1) (p)->lpVtbl->Init(p, a0, a1)
#define IDirect3DRMDevice_InitFromD3D(p, a0, a1) (p)->lpVtbl->InitFromD3D(p, a0, a1)
#define IDirect3DRMDevice_InitFromClipper(p, a0, a1, a2, a3) (p)->lpVtbl->InitFromClipper(p, a0, a1, a2, a3)
#define IDirect3DRMDevice_Update(p) (p)->lpVtbl->Update(p)
#define IDirect3DRMDevice_AddUpdateCallback(p, a0, a1) (p)->lpVtbl->AddUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice_DeleteUpdateCallback(p, a0, a1) (p)->lpVtbl->DeleteUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice_SetBufferCount(p, a0) (p)->lpVtbl->SetBufferCount(p, a0)
#define IDirect3DRMDevice_GetBufferCount(p) (p)->lpVtbl->GetBufferCount(p)
#define IDirect3DRMDevice_SetDither(p, a0) (p)->lpVtbl->SetDither(p, a0)
#define IDirect3DRMDevice_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMDevice_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMDevice_SetTextureQuality(p, a0) (p)->lpVtbl->SetTextureQuality(p, a0)
#define IDirect3DRMDevice_GetViewports(p, a0) (p)->lpVtbl->GetViewports(p, a0)
#define IDirect3DRMDevice_GetDither(p) (p)->lpVtbl->GetDither(p)
#define IDirect3DRMDevice_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMDevice_GetHeight(p) (p)->lpVtbl->GetHeight(p)
#define IDirect3DRMDevice_GetWidth(p) (p)->lpVtbl->GetWidth(p)
#define IDirect3DRMDevice_GetTrianglesDrawn(p) (p)->lpVtbl->GetTrianglesDrawn(p)
#define IDirect3DRMDevice_GetWireframeOptions(p) (p)->lpVtbl->GetWireframeOptions(p)
#define IDirect3DRMDevice_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMDevice_GetColorModel(p) (p)->lpVtbl->GetColorModel(p)
#define IDirect3DRMDevice_GetTextureQuality(p) (p)->lpVtbl->GetTextureQuality(p)
#define IDirect3DRMDevice_GetDirect3DDevice(p, a0) (p)->lpVtbl->GetDirect3DDevice(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMDevice2
DECLARE_INTERFACE_(IDirect3DRMDevice2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ ULONG width, ULONG height) PURE;
  STDMETHOD(InitFromD3D)(THIS_ LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev) PURE;
  STDMETHOD(InitFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height) PURE;
  STDMETHOD(Update)(THIS) PURE;
  STDMETHOD(AddUpdateCallback)(THIS_ D3DRMUPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteUpdateCallback)(THIS_ D3DRMUPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetBufferCount)(THIS_ DWORD count) PURE;
  STDMETHOD_(DWORD, GetBufferCount)(THIS) PURE;
  STDMETHOD(SetDither)(THIS_ BOOL dither) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetTextureQuality)(THIS_ D3DRMTEXTUREQUALITY quality) PURE;
  STDMETHOD(GetViewports)(THIS_ LPDIRECT3DRMVIEWPORTARRAY FAR *array) PURE;
  STDMETHOD_(BOOL, GetDither)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetHeight)(THIS) PURE;
  STDMETHOD_(DWORD, GetWidth)(THIS) PURE;
  STDMETHOD_(DWORD, GetTrianglesDrawn)(THIS) PURE;
  STDMETHOD_(DWORD, GetWireframeOptions)(THIS) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(D3DCOLORMODEL, GetColorModel)(THIS) PURE;
  STDMETHOD_(D3DRMTEXTUREQUALITY, GetTextureQuality)(THIS) PURE;
  STDMETHOD(GetDirect3DDevice)(THIS_ LPDIRECT3DDEVICE FAR *dev) PURE;
  STDMETHOD(InitFromD3D2)(THIS_ LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev) PURE;
  STDMETHOD(InitFromSurface)(THIS_ LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back) PURE;
  STDMETHOD(SetRenderMode)(THIS_ DWORD flags) PURE;
  STDMETHOD_(DWORD, GetRenderMode)(THIS) PURE;
  STDMETHOD(GetDirect3DDevice2)(THIS_ LPDIRECT3DDEVICE2 FAR *dev) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMDevice2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMDevice2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMDevice2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMDevice2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMDevice2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMDevice2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMDevice2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMDevice2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMDevice2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMDevice2_Init(p, a0, a1) (p)->lpVtbl->Init(p, a0, a1)
#define IDirect3DRMDevice2_InitFromD3D(p, a0, a1) (p)->lpVtbl->InitFromD3D(p, a0, a1)
#define IDirect3DRMDevice2_InitFromClipper(p, a0, a1, a2, a3) (p)->lpVtbl->InitFromClipper(p, a0, a1, a2, a3)
#define IDirect3DRMDevice2_Update(p) (p)->lpVtbl->Update(p)
#define IDirect3DRMDevice2_AddUpdateCallback(p, a0, a1) (p)->lpVtbl->AddUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice2_DeleteUpdateCallback(p, a0, a1) (p)->lpVtbl->DeleteUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice2_SetBufferCount(p, a0) (p)->lpVtbl->SetBufferCount(p, a0)
#define IDirect3DRMDevice2_GetBufferCount(p) (p)->lpVtbl->GetBufferCount(p)
#define IDirect3DRMDevice2_SetDither(p, a0) (p)->lpVtbl->SetDither(p, a0)
#define IDirect3DRMDevice2_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMDevice2_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMDevice2_SetTextureQuality(p, a0) (p)->lpVtbl->SetTextureQuality(p, a0)
#define IDirect3DRMDevice2_GetViewports(p, a0) (p)->lpVtbl->GetViewports(p, a0)
#define IDirect3DRMDevice2_GetDither(p) (p)->lpVtbl->GetDither(p)
#define IDirect3DRMDevice2_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMDevice2_GetHeight(p) (p)->lpVtbl->GetHeight(p)
#define IDirect3DRMDevice2_GetWidth(p) (p)->lpVtbl->GetWidth(p)
#define IDirect3DRMDevice2_GetTrianglesDrawn(p) (p)->lpVtbl->GetTrianglesDrawn(p)
#define IDirect3DRMDevice2_GetWireframeOptions(p) (p)->lpVtbl->GetWireframeOptions(p)
#define IDirect3DRMDevice2_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMDevice2_GetColorModel(p) (p)->lpVtbl->GetColorModel(p)
#define IDirect3DRMDevice2_GetTextureQuality(p) (p)->lpVtbl->GetTextureQuality(p)
#define IDirect3DRMDevice2_GetDirect3DDevice(p, a0) (p)->lpVtbl->GetDirect3DDevice(p, a0)
#define IDirect3DRMDevice2_InitFromD3D2(p, a0, a1) (p)->lpVtbl->InitFromD3D2(p, a0, a1)
#define IDirect3DRMDevice2_InitFromSurface(p, a0, a1, a2) (p)->lpVtbl->InitFromSurface(p, a0, a1, a2)
#define IDirect3DRMDevice2_SetRenderMode(p, a0) (p)->lpVtbl->SetRenderMode(p, a0)
#define IDirect3DRMDevice2_GetRenderMode(p) (p)->lpVtbl->GetRenderMode(p)
#define IDirect3DRMDevice2_GetDirect3DDevice2(p, a0) (p)->lpVtbl->GetDirect3DDevice2(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMDevice3
DECLARE_INTERFACE_(IDirect3DRMDevice3, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ ULONG width, ULONG height) PURE;
  STDMETHOD(InitFromD3D)(THIS_ LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev) PURE;
  STDMETHOD(InitFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height) PURE;
  STDMETHOD(Update)(THIS) PURE;
  STDMETHOD(AddUpdateCallback)(THIS_ D3DRMDEVICE3UPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteUpdateCallback)(THIS_ D3DRMDEVICE3UPDATECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetBufferCount)(THIS_ DWORD count) PURE;
  STDMETHOD_(DWORD, GetBufferCount)(THIS) PURE;
  STDMETHOD(SetDither)(THIS_ BOOL dither) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetTextureQuality)(THIS_ D3DRMTEXTUREQUALITY quality) PURE;
  STDMETHOD(GetViewports)(THIS_ LPDIRECT3DRMVIEWPORTARRAY FAR *array) PURE;
  STDMETHOD_(BOOL, GetDither)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetHeight)(THIS) PURE;
  STDMETHOD_(DWORD, GetWidth)(THIS) PURE;
  STDMETHOD_(DWORD, GetTrianglesDrawn)(THIS) PURE;
  STDMETHOD_(DWORD, GetWireframeOptions)(THIS) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(D3DCOLORMODEL, GetColorModel)(THIS) PURE;
  STDMETHOD_(D3DRMTEXTUREQUALITY, GetTextureQuality)(THIS) PURE;
  STDMETHOD(GetDirect3DDevice)(THIS_ LPDIRECT3DDEVICE FAR *dev) PURE;
  STDMETHOD(InitFromD3D2)(THIS_ LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev) PURE;
  STDMETHOD(InitFromSurface)(THIS_ LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back) PURE;
  STDMETHOD(SetRenderMode)(THIS_ DWORD flags) PURE;
  STDMETHOD_(DWORD, GetRenderMode)(THIS) PURE;
  STDMETHOD(GetDirect3DDevice2)(THIS_ LPDIRECT3DDEVICE2 FAR *dev) PURE;
  STDMETHOD(FindPreferredTextureFormat)(THIS_ DWORD bitdepths, DWORD flags, LPDDPIXELFORMAT pf) PURE;
  STDMETHOD(RenderStateChange)(THIS_ D3DRENDERSTATETYPE type, DWORD val, DWORD flags) PURE;
  STDMETHOD(LightStateChange)(THIS_ D3DLIGHTSTATETYPE type, DWORD val, DWORD flags) PURE;
  STDMETHOD(GetStateChangeOptions)(THIS_ DWORD state_class, DWORD state, LPDWORD flags) PURE;
  STDMETHOD(SetStateChangeOptions)(THIS_ DWORD state_class, DWORD state, DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMDevice3_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMDevice3_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMDevice3_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMDevice3_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMDevice3_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice3_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMDevice3_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMDevice3_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMDevice3_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMDevice3_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMDevice3_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMDevice3_Init(p, a0, a1) (p)->lpVtbl->Init(p, a0, a1)
#define IDirect3DRMDevice3_InitFromD3D(p, a0, a1) (p)->lpVtbl->InitFromD3D(p, a0, a1)
#define IDirect3DRMDevice3_InitFromClipper(p, a0, a1, a2, a3) (p)->lpVtbl->InitFromClipper(p, a0, a1, a2, a3)
#define IDirect3DRMDevice3_Update(p) (p)->lpVtbl->Update(p)
#define IDirect3DRMDevice3_AddUpdateCallback(p, a0, a1) (p)->lpVtbl->AddUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice3_DeleteUpdateCallback(p, a0, a1) (p)->lpVtbl->DeleteUpdateCallback(p, a0, a1)
#define IDirect3DRMDevice3_SetBufferCount(p, a0) (p)->lpVtbl->SetBufferCount(p, a0)
#define IDirect3DRMDevice3_GetBufferCount(p) (p)->lpVtbl->GetBufferCount(p)
#define IDirect3DRMDevice3_SetDither(p, a0) (p)->lpVtbl->SetDither(p, a0)
#define IDirect3DRMDevice3_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMDevice3_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMDevice3_SetTextureQuality(p, a0) (p)->lpVtbl->SetTextureQuality(p, a0)
#define IDirect3DRMDevice3_GetViewports(p, a0) (p)->lpVtbl->GetViewports(p, a0)
#define IDirect3DRMDevice3_GetDither(p) (p)->lpVtbl->GetDither(p)
#define IDirect3DRMDevice3_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMDevice3_GetHeight(p) (p)->lpVtbl->GetHeight(p)
#define IDirect3DRMDevice3_GetWidth(p) (p)->lpVtbl->GetWidth(p)
#define IDirect3DRMDevice3_GetTrianglesDrawn(p) (p)->lpVtbl->GetTrianglesDrawn(p)
#define IDirect3DRMDevice3_GetWireframeOptions(p) (p)->lpVtbl->GetWireframeOptions(p)
#define IDirect3DRMDevice3_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMDevice3_GetColorModel(p) (p)->lpVtbl->GetColorModel(p)
#define IDirect3DRMDevice3_GetTextureQuality(p) (p)->lpVtbl->GetTextureQuality(p)
#define IDirect3DRMDevice3_GetDirect3DDevice(p, a0) (p)->lpVtbl->GetDirect3DDevice(p, a0)
#define IDirect3DRMDevice3_InitFromD3D2(p, a0, a1) (p)->lpVtbl->InitFromD3D2(p, a0, a1)
#define IDirect3DRMDevice3_InitFromSurface(p, a0, a1, a2) (p)->lpVtbl->InitFromSurface(p, a0, a1, a2)
#define IDirect3DRMDevice3_SetRenderMode(p, a0) (p)->lpVtbl->SetRenderMode(p, a0)
#define IDirect3DRMDevice3_GetRenderMode(p) (p)->lpVtbl->GetRenderMode(p)
#define IDirect3DRMDevice3_GetDirect3DDevice2(p, a0) (p)->lpVtbl->GetDirect3DDevice2(p, a0)
#define IDirect3DRMDevice3_FindPreferredTextureFormat(p, a0, a1, a2) (p)->lpVtbl->FindPreferredTextureFormat(p, a0, a1, a2)
#define IDirect3DRMDevice3_RenderStateChange(p, a0, a1, a2) (p)->lpVtbl->RenderStateChange(p, a0, a1, a2)
#define IDirect3DRMDevice3_LightStateChange(p, a0, a1, a2) (p)->lpVtbl->LightStateChange(p, a0, a1, a2)
#define IDirect3DRMDevice3_GetStateChangeOptions(p, a0, a1, a2) (p)->lpVtbl->GetStateChangeOptions(p, a0, a1, a2)
#define IDirect3DRMDevice3_SetStateChangeOptions(p, a0, a1, a2) (p)->lpVtbl->SetStateChangeOptions(p, a0, a1, a2)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMViewport
DECLARE_INTERFACE_(IDirect3DRMViewport, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ LPDIRECT3DRMDEVICE dev, LPDIRECT3DRMFRAME camera, DWORD x, DWORD y, DWORD width, DWORD height) PURE;
  STDMETHOD(Clear)(THIS) PURE;
  STDMETHOD(Render)(THIS_ LPDIRECT3DRMFRAME frame) PURE;
  STDMETHOD(SetFront)(THIS_ D3DVALUE front) PURE;
  STDMETHOD(SetBack)(THIS_ D3DVALUE back) PURE;
  STDMETHOD(SetField)(THIS_ D3DVALUE field) PURE;
  STDMETHOD(SetUniformScaling)(THIS_ BOOL scale) PURE;
  STDMETHOD(SetCamera)(THIS_ LPDIRECT3DRMFRAME camera) PURE;
  STDMETHOD(SetProjection)(THIS_ D3DRMPROJECTIONTYPE type) PURE;
  STDMETHOD(Transform)(THIS_ D3DRMVECTOR4D FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(InverseTransform)(THIS_ D3DVECTOR FAR *d, D3DRMVECTOR4D FAR *s) PURE;
  STDMETHOD(Configure)(THIS_ LONG x, LONG y, DWORD width, DWORD height) PURE;
  STDMETHOD(ForceUpdate)(THIS_ DWORD x1, DWORD y1, DWORD x2, DWORD y2) PURE;
  STDMETHOD(SetPlane)(THIS_ D3DVALUE left, D3DVALUE right, D3DVALUE bottom, D3DVALUE top) PURE;
  STDMETHOD(GetCamera)(THIS_ LPDIRECT3DRMFRAME FAR *camera) PURE;
  STDMETHOD(GetDevice)(THIS_ LPDIRECT3DRMDEVICE FAR *dev) PURE;
  STDMETHOD(GetPlane)(THIS_ D3DVALUE FAR *left, D3DVALUE FAR *right, D3DVALUE FAR *bottom, D3DVALUE FAR *top) PURE;
  STDMETHOD(Pick)(THIS_ LONG x, LONG y, LPDIRECT3DRMPICKEDARRAY FAR *visuals) PURE;
  STDMETHOD_(BOOL, GetUniformScaling)(THIS) PURE;
  STDMETHOD_(LONG, GetX)(THIS) PURE;
  STDMETHOD_(LONG, GetY)(THIS) PURE;
  STDMETHOD_(DWORD, GetWidth)(THIS) PURE;
  STDMETHOD_(DWORD, GetHeight)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetField)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetBack)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetFront)(THIS) PURE;
  STDMETHOD_(D3DRMPROJECTIONTYPE, GetProjection)(THIS) PURE;
  STDMETHOD(GetDirect3DViewport)(THIS_ LPDIRECT3DVIEWPORT FAR *viewport) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMViewport_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMViewport_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMViewport_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMViewport_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMViewport_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMViewport_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMViewport_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMViewport_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMViewport_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMViewport_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMViewport_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMViewport_Init(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->Init(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMViewport_Clear(p) (p)->lpVtbl->Clear(p)
#define IDirect3DRMViewport_Render(p, a0) (p)->lpVtbl->Render(p, a0)
#define IDirect3DRMViewport_SetFront(p, a0) (p)->lpVtbl->SetFront(p, a0)
#define IDirect3DRMViewport_SetBack(p, a0) (p)->lpVtbl->SetBack(p, a0)
#define IDirect3DRMViewport_SetField(p, a0) (p)->lpVtbl->SetField(p, a0)
#define IDirect3DRMViewport_SetUniformScaling(p, a0) (p)->lpVtbl->SetUniformScaling(p, a0)
#define IDirect3DRMViewport_SetCamera(p, a0) (p)->lpVtbl->SetCamera(p, a0)
#define IDirect3DRMViewport_SetProjection(p, a0) (p)->lpVtbl->SetProjection(p, a0)
#define IDirect3DRMViewport_Transform(p, a0, a1) (p)->lpVtbl->Transform(p, a0, a1)
#define IDirect3DRMViewport_InverseTransform(p, a0, a1) (p)->lpVtbl->InverseTransform(p, a0, a1)
#define IDirect3DRMViewport_Configure(p, a0, a1, a2, a3) (p)->lpVtbl->Configure(p, a0, a1, a2, a3)
#define IDirect3DRMViewport_ForceUpdate(p, a0, a1, a2, a3) (p)->lpVtbl->ForceUpdate(p, a0, a1, a2, a3)
#define IDirect3DRMViewport_SetPlane(p, a0, a1, a2, a3) (p)->lpVtbl->SetPlane(p, a0, a1, a2, a3)
#define IDirect3DRMViewport_GetCamera(p, a0) (p)->lpVtbl->GetCamera(p, a0)
#define IDirect3DRMViewport_GetDevice(p, a0) (p)->lpVtbl->GetDevice(p, a0)
#define IDirect3DRMViewport_GetPlane(p, a0, a1, a2, a3) (p)->lpVtbl->GetPlane(p, a0, a1, a2, a3)
#define IDirect3DRMViewport_Pick(p, a0, a1, a2) (p)->lpVtbl->Pick(p, a0, a1, a2)
#define IDirect3DRMViewport_GetUniformScaling(p) (p)->lpVtbl->GetUniformScaling(p)
#define IDirect3DRMViewport_GetX(p) (p)->lpVtbl->GetX(p)
#define IDirect3DRMViewport_GetY(p) (p)->lpVtbl->GetY(p)
#define IDirect3DRMViewport_GetWidth(p) (p)->lpVtbl->GetWidth(p)
#define IDirect3DRMViewport_GetHeight(p) (p)->lpVtbl->GetHeight(p)
#define IDirect3DRMViewport_GetField(p) (p)->lpVtbl->GetField(p)
#define IDirect3DRMViewport_GetBack(p) (p)->lpVtbl->GetBack(p)
#define IDirect3DRMViewport_GetFront(p) (p)->lpVtbl->GetFront(p)
#define IDirect3DRMViewport_GetProjection(p) (p)->lpVtbl->GetProjection(p)
#define IDirect3DRMViewport_GetDirect3DViewport(p, a0) (p)->lpVtbl->GetDirect3DViewport(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMViewport2
DECLARE_INTERFACE_(IDirect3DRMViewport2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ LPDIRECT3DRMDEVICE3 dev, LPDIRECT3DRMFRAME3 camera, DWORD x, DWORD y, DWORD width, DWORD height) PURE;
  STDMETHOD(Clear)(THIS_ DWORD flags) PURE;
  STDMETHOD(Render)(THIS_ LPDIRECT3DRMFRAME3 frame) PURE;
  STDMETHOD(SetFront)(THIS_ D3DVALUE front) PURE;
  STDMETHOD(SetBack)(THIS_ D3DVALUE back) PURE;
  STDMETHOD(SetField)(THIS_ D3DVALUE field) PURE;
  STDMETHOD(SetUniformScaling)(THIS_ BOOL scale) PURE;
  STDMETHOD(SetCamera)(THIS_ LPDIRECT3DRMFRAME3 camera) PURE;
  STDMETHOD(SetProjection)(THIS_ D3DRMPROJECTIONTYPE type) PURE;
  STDMETHOD(Transform)(THIS_ D3DRMVECTOR4D FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(InverseTransform)(THIS_ D3DVECTOR FAR *d, D3DRMVECTOR4D FAR *s) PURE;
  STDMETHOD(Configure)(THIS_ LONG x, LONG y, DWORD width, DWORD height) PURE;
  STDMETHOD(ForceUpdate)(THIS_ DWORD x1, DWORD y1, DWORD x2, DWORD y2) PURE;
  STDMETHOD(SetPlane)(THIS_ D3DVALUE left, D3DVALUE right, D3DVALUE bottom, D3DVALUE top) PURE;
  STDMETHOD(GetCamera)(THIS_ LPDIRECT3DRMFRAME3 FAR *camera) PURE;
  STDMETHOD(GetDevice)(THIS_ LPDIRECT3DRMDEVICE3 FAR *dev) PURE;
  STDMETHOD(GetPlane)(THIS_ D3DVALUE FAR *left, D3DVALUE FAR *right, D3DVALUE FAR *bottom, D3DVALUE FAR *top) PURE;
  STDMETHOD(Pick)(THIS_ LONG x, LONG y, LPDIRECT3DRMPICKEDARRAY FAR *visuals) PURE;
  STDMETHOD_(BOOL, GetUniformScaling)(THIS) PURE;
  STDMETHOD_(LONG, GetX)(THIS) PURE;
  STDMETHOD_(LONG, GetY)(THIS) PURE;
  STDMETHOD_(DWORD, GetWidth)(THIS) PURE;
  STDMETHOD_(DWORD, GetHeight)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetField)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetBack)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetFront)(THIS) PURE;
  STDMETHOD_(D3DRMPROJECTIONTYPE, GetProjection)(THIS) PURE;
  STDMETHOD(GetDirect3DViewport)(THIS_ LPDIRECT3DVIEWPORT FAR *viewport) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMViewport2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMViewport2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMViewport2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMViewport2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMViewport2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMViewport2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMViewport2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMViewport2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMViewport2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMViewport2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMViewport2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMViewport2_Init(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->Init(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMViewport2_Clear(p, a0) (p)->lpVtbl->Clear(p, a0)
#define IDirect3DRMViewport2_Render(p, a0) (p)->lpVtbl->Render(p, a0)
#define IDirect3DRMViewport2_SetFront(p, a0) (p)->lpVtbl->SetFront(p, a0)
#define IDirect3DRMViewport2_SetBack(p, a0) (p)->lpVtbl->SetBack(p, a0)
#define IDirect3DRMViewport2_SetField(p, a0) (p)->lpVtbl->SetField(p, a0)
#define IDirect3DRMViewport2_SetUniformScaling(p, a0) (p)->lpVtbl->SetUniformScaling(p, a0)
#define IDirect3DRMViewport2_SetCamera(p, a0) (p)->lpVtbl->SetCamera(p, a0)
#define IDirect3DRMViewport2_SetProjection(p, a0) (p)->lpVtbl->SetProjection(p, a0)
#define IDirect3DRMViewport2_Transform(p, a0, a1) (p)->lpVtbl->Transform(p, a0, a1)
#define IDirect3DRMViewport2_InverseTransform(p, a0, a1) (p)->lpVtbl->InverseTransform(p, a0, a1)
#define IDirect3DRMViewport2_Configure(p, a0, a1, a2, a3) (p)->lpVtbl->Configure(p, a0, a1, a2, a3)
#define IDirect3DRMViewport2_ForceUpdate(p, a0, a1, a2, a3) (p)->lpVtbl->ForceUpdate(p, a0, a1, a2, a3)
#define IDirect3DRMViewport2_SetPlane(p, a0, a1, a2, a3) (p)->lpVtbl->SetPlane(p, a0, a1, a2, a3)
#define IDirect3DRMViewport2_GetCamera(p, a0) (p)->lpVtbl->GetCamera(p, a0)
#define IDirect3DRMViewport2_GetDevice(p, a0) (p)->lpVtbl->GetDevice(p, a0)
#define IDirect3DRMViewport2_GetPlane(p, a0, a1, a2, a3) (p)->lpVtbl->GetPlane(p, a0, a1, a2, a3)
#define IDirect3DRMViewport2_Pick(p, a0, a1, a2) (p)->lpVtbl->Pick(p, a0, a1, a2)
#define IDirect3DRMViewport2_GetUniformScaling(p) (p)->lpVtbl->GetUniformScaling(p)
#define IDirect3DRMViewport2_GetX(p) (p)->lpVtbl->GetX(p)
#define IDirect3DRMViewport2_GetY(p) (p)->lpVtbl->GetY(p)
#define IDirect3DRMViewport2_GetWidth(p) (p)->lpVtbl->GetWidth(p)
#define IDirect3DRMViewport2_GetHeight(p) (p)->lpVtbl->GetHeight(p)
#define IDirect3DRMViewport2_GetField(p) (p)->lpVtbl->GetField(p)
#define IDirect3DRMViewport2_GetBack(p) (p)->lpVtbl->GetBack(p)
#define IDirect3DRMViewport2_GetFront(p) (p)->lpVtbl->GetFront(p)
#define IDirect3DRMViewport2_GetProjection(p) (p)->lpVtbl->GetProjection(p)
#define IDirect3DRMViewport2_GetDirect3DViewport(p, a0) (p)->lpVtbl->GetDirect3DViewport(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFrame
DECLARE_INTERFACE_(IDirect3DRMFrame, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddChild)(THIS_ LPDIRECT3DRMFRAME child) PURE;
  STDMETHOD(AddLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(AddMoveCallback)(THIS_ D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(AddTransform)(THIS_ D3DRMCOMBINETYPE type, D3DRMMATRIX4D matrix) PURE;
  STDMETHOD(AddTranslation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddScale)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(AddRotation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(AddVisual)(THIS_ LPDIRECT3DRMVISUAL visual) PURE;
  STDMETHOD(GetChildren)(THIS_ LPDIRECT3DRMFRAMEARRAY FAR *children) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
  STDMETHOD(GetLights)(THIS_ LPDIRECT3DRMLIGHTARRAY FAR *lights) PURE;
  STDMETHOD_(D3DRMMATERIALMODE, GetMaterialMode)(THIS) PURE;
  STDMETHOD(GetParent)(THIS_ LPDIRECT3DRMFRAME FAR *parent) PURE;
  STDMETHOD(GetPosition)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR return_position) PURE;
  STDMETHOD(GetRotation)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR axis, LPD3DVALUE return_theta) PURE;
  STDMETHOD(GetScene)(THIS_ LPDIRECT3DRMFRAME FAR *scene) PURE;
  STDMETHOD_(D3DRMSORTMODE, GetSortMode)(THIS) PURE;
  STDMETHOD(GetTexture)(THIS_ LPDIRECT3DRMTEXTURE FAR *tex) PURE;
  STDMETHOD(GetTransform)(THIS_ D3DRMMATRIX4D return_matrix) PURE;
  STDMETHOD(GetVelocity)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR return_velocity, BOOL with_rotation) PURE;
  STDMETHOD(GetOrientation)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR dir, LPD3DVECTOR up) PURE;
  STDMETHOD(GetVisuals)(THIS_ LPDIRECT3DRMVISUALARRAY FAR *visuals) PURE;
  STDMETHOD(GetTextureTopology)(THIS_ BOOL FAR *wrap_u, BOOL FAR *wrap_v) PURE;
  STDMETHOD(InverseTransform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(LookAt)(THIS_ LPDIRECT3DRMFRAME target, LPDIRECT3DRMFRAME reference, D3DRMFRAMECONSTRAINT constraint) PURE;
  STDMETHOD(Move)(THIS_ D3DVALUE delta) PURE;
  STDMETHOD(DeleteChild)(THIS_ LPDIRECT3DRMFRAME child) PURE;
  STDMETHOD(DeleteLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(DeleteMoveCallback)(THIS_ D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteVisual)(THIS_ LPDIRECT3DRMVISUAL visual) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneBackground)(THIS) PURE;
  STDMETHOD(GetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE FAR *surface) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneFogColor)(THIS) PURE;
  STDMETHOD_(BOOL, GetSceneFogEnable)(THIS) PURE;
  STDMETHOD_(D3DRMFOGMODE, GetSceneFogMode)(THIS) PURE;
  STDMETHOD(GetSceneFogParams)(THIS_ D3DVALUE FAR *return_start, D3DVALUE FAR *return_end, D3DVALUE FAR *return_density) PURE;
  STDMETHOD(SetSceneBackground)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneBackgroundRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(SetSceneBackgroundImage)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetSceneFogEnable)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetSceneFogColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneFogMode)(THIS_ D3DRMFOGMODE mode) PURE;
  STDMETHOD(SetSceneFogParams)(THIS_ D3DVALUE start, D3DVALUE end, D3DVALUE density) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD_(D3DRMZBUFFERMODE, GetZbufferMode)(THIS) PURE;
  STDMETHOD(SetMaterialMode)(THIS_ D3DRMMATERIALMODE mode) PURE;
  STDMETHOD(SetOrientation)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) PURE;
  STDMETHOD(SetPosition)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetRotation)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(SetSortMode)(THIS_ D3DRMSORTMODE mode) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(SetVelocity)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, BOOL with_rotation) PURE;
  STDMETHOD(SetZbufferMode)(THIS_ D3DRMZBUFFERMODE mode) PURE;
  STDMETHOD(Transform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFrame_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFrame_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFrame_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFrame_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMFrame_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMFrame_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMFrame_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMFrame_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMFrame_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMFrame_AddChild(p, a0) (p)->lpVtbl->AddChild(p, a0)
#define IDirect3DRMFrame_AddLight(p, a0) (p)->lpVtbl->AddLight(p, a0)
#define IDirect3DRMFrame_AddMoveCallback(p, a0, a1) (p)->lpVtbl->AddMoveCallback(p, a0, a1)
#define IDirect3DRMFrame_AddTransform(p, a0, a1) (p)->lpVtbl->AddTransform(p, a0, a1)
#define IDirect3DRMFrame_AddTranslation(p, a0, a1, a2, a3) (p)->lpVtbl->AddTranslation(p, a0, a1, a2, a3)
#define IDirect3DRMFrame_AddScale(p, a0, a1, a2, a3) (p)->lpVtbl->AddScale(p, a0, a1, a2, a3)
#define IDirect3DRMFrame_AddRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->AddRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame_AddVisual(p, a0) (p)->lpVtbl->AddVisual(p, a0)
#define IDirect3DRMFrame_GetChildren(p, a0) (p)->lpVtbl->GetChildren(p, a0)
#define IDirect3DRMFrame_GetColor(p) (p)->lpVtbl->GetColor(p)
#define IDirect3DRMFrame_GetLights(p, a0) (p)->lpVtbl->GetLights(p, a0)
#define IDirect3DRMFrame_GetMaterialMode(p) (p)->lpVtbl->GetMaterialMode(p)
#define IDirect3DRMFrame_GetParent(p, a0) (p)->lpVtbl->GetParent(p, a0)
#define IDirect3DRMFrame_GetPosition(p, a0, a1) (p)->lpVtbl->GetPosition(p, a0, a1)
#define IDirect3DRMFrame_GetRotation(p, a0, a1, a2) (p)->lpVtbl->GetRotation(p, a0, a1, a2)
#define IDirect3DRMFrame_GetScene(p, a0) (p)->lpVtbl->GetScene(p, a0)
#define IDirect3DRMFrame_GetSortMode(p) (p)->lpVtbl->GetSortMode(p)
#define IDirect3DRMFrame_GetTexture(p, a0) (p)->lpVtbl->GetTexture(p, a0)
#define IDirect3DRMFrame_GetTransform(p, a0) (p)->lpVtbl->GetTransform(p, a0)
#define IDirect3DRMFrame_GetVelocity(p, a0, a1, a2) (p)->lpVtbl->GetVelocity(p, a0, a1, a2)
#define IDirect3DRMFrame_GetOrientation(p, a0, a1, a2) (p)->lpVtbl->GetOrientation(p, a0, a1, a2)
#define IDirect3DRMFrame_GetVisuals(p, a0) (p)->lpVtbl->GetVisuals(p, a0)
#define IDirect3DRMFrame_GetTextureTopology(p, a0, a1) (p)->lpVtbl->GetTextureTopology(p, a0, a1)
#define IDirect3DRMFrame_InverseTransform(p, a0, a1) (p)->lpVtbl->InverseTransform(p, a0, a1)
#define IDirect3DRMFrame_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame_LookAt(p, a0, a1, a2) (p)->lpVtbl->LookAt(p, a0, a1, a2)
#define IDirect3DRMFrame_Move(p, a0) (p)->lpVtbl->Move(p, a0)
#define IDirect3DRMFrame_DeleteChild(p, a0) (p)->lpVtbl->DeleteChild(p, a0)
#define IDirect3DRMFrame_DeleteLight(p, a0) (p)->lpVtbl->DeleteLight(p, a0)
#define IDirect3DRMFrame_DeleteMoveCallback(p, a0, a1) (p)->lpVtbl->DeleteMoveCallback(p, a0, a1)
#define IDirect3DRMFrame_DeleteVisual(p, a0) (p)->lpVtbl->DeleteVisual(p, a0)
#define IDirect3DRMFrame_GetSceneBackground(p) (p)->lpVtbl->GetSceneBackground(p)
#define IDirect3DRMFrame_GetSceneBackgroundDepth(p, a0) (p)->lpVtbl->GetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame_GetSceneFogColor(p) (p)->lpVtbl->GetSceneFogColor(p)
#define IDirect3DRMFrame_GetSceneFogEnable(p) (p)->lpVtbl->GetSceneFogEnable(p)
#define IDirect3DRMFrame_GetSceneFogMode(p) (p)->lpVtbl->GetSceneFogMode(p)
#define IDirect3DRMFrame_GetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->GetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame_SetSceneBackground(p, a0) (p)->lpVtbl->SetSceneBackground(p, a0)
#define IDirect3DRMFrame_SetSceneBackgroundRGB(p, a0, a1, a2) (p)->lpVtbl->SetSceneBackgroundRGB(p, a0, a1, a2)
#define IDirect3DRMFrame_SetSceneBackgroundDepth(p, a0) (p)->lpVtbl->SetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame_SetSceneBackgroundImage(p, a0) (p)->lpVtbl->SetSceneBackgroundImage(p, a0)
#define IDirect3DRMFrame_SetSceneFogEnable(p, a0) (p)->lpVtbl->SetSceneFogEnable(p, a0)
#define IDirect3DRMFrame_SetSceneFogColor(p, a0) (p)->lpVtbl->SetSceneFogColor(p, a0)
#define IDirect3DRMFrame_SetSceneFogMode(p, a0) (p)->lpVtbl->SetSceneFogMode(p, a0)
#define IDirect3DRMFrame_SetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->SetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMFrame_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMFrame_GetZbufferMode(p) (p)->lpVtbl->GetZbufferMode(p)
#define IDirect3DRMFrame_SetMaterialMode(p, a0) (p)->lpVtbl->SetMaterialMode(p, a0)
#define IDirect3DRMFrame_SetOrientation(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->SetOrientation(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRMFrame_SetPosition(p, a0, a1, a2, a3) (p)->lpVtbl->SetPosition(p, a0, a1, a2, a3)
#define IDirect3DRMFrame_SetRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame_SetSortMode(p, a0) (p)->lpVtbl->SetSortMode(p, a0)
#define IDirect3DRMFrame_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMFrame_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMFrame_SetVelocity(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetVelocity(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame_SetZbufferMode(p, a0) (p)->lpVtbl->SetZbufferMode(p, a0)
#define IDirect3DRMFrame_Transform(p, a0, a1) (p)->lpVtbl->Transform(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFrame2
DECLARE_INTERFACE_(IDirect3DRMFrame2, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddChild)(THIS_ LPDIRECT3DRMFRAME child) PURE;
  STDMETHOD(AddLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(AddMoveCallback)(THIS_ D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(AddTransform)(THIS_ D3DRMCOMBINETYPE type, D3DRMMATRIX4D matrix) PURE;
  STDMETHOD(AddTranslation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddScale)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(AddRotation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(AddVisual)(THIS_ LPDIRECT3DRMVISUAL visual) PURE;
  STDMETHOD(GetChildren)(THIS_ LPDIRECT3DRMFRAMEARRAY FAR *children) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
  STDMETHOD(GetLights)(THIS_ LPDIRECT3DRMLIGHTARRAY FAR *lights) PURE;
  STDMETHOD_(D3DRMMATERIALMODE, GetMaterialMode)(THIS) PURE;
  STDMETHOD(GetParent)(THIS_ LPDIRECT3DRMFRAME FAR *parent) PURE;
  STDMETHOD(GetPosition)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR return_position) PURE;
  STDMETHOD(GetRotation)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR axis, LPD3DVALUE return_theta) PURE;
  STDMETHOD(GetScene)(THIS_ LPDIRECT3DRMFRAME FAR *scene) PURE;
  STDMETHOD_(D3DRMSORTMODE, GetSortMode)(THIS) PURE;
  STDMETHOD(GetTexture)(THIS_ LPDIRECT3DRMTEXTURE FAR *tex) PURE;
  STDMETHOD(GetTransform)(THIS_ D3DRMMATRIX4D return_matrix) PURE;
  STDMETHOD(GetVelocity)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR return_velocity, BOOL with_rotation) PURE;
  STDMETHOD(GetOrientation)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DVECTOR dir, LPD3DVECTOR up) PURE;
  STDMETHOD(GetVisuals)(THIS_ LPDIRECT3DRMVISUALARRAY FAR *visuals) PURE;
  STDMETHOD(GetTextureTopology)(THIS_ BOOL FAR *wrap_u, BOOL FAR *wrap_v) PURE;
  STDMETHOD(InverseTransform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(LookAt)(THIS_ LPDIRECT3DRMFRAME target, LPDIRECT3DRMFRAME reference, D3DRMFRAMECONSTRAINT constraint) PURE;
  STDMETHOD(Move)(THIS_ D3DVALUE delta) PURE;
  STDMETHOD(DeleteChild)(THIS_ LPDIRECT3DRMFRAME child) PURE;
  STDMETHOD(DeleteLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(DeleteMoveCallback)(THIS_ D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteVisual)(THIS_ LPDIRECT3DRMVISUAL visual) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneBackground)(THIS) PURE;
  STDMETHOD(GetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE FAR *surface) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneFogColor)(THIS) PURE;
  STDMETHOD_(BOOL, GetSceneFogEnable)(THIS) PURE;
  STDMETHOD_(D3DRMFOGMODE, GetSceneFogMode)(THIS) PURE;
  STDMETHOD(GetSceneFogParams)(THIS_ D3DVALUE FAR *return_start, D3DVALUE FAR *return_end, D3DVALUE FAR *return_density) PURE;
  STDMETHOD(SetSceneBackground)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneBackgroundRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(SetSceneBackgroundImage)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetSceneFogEnable)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetSceneFogColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneFogMode)(THIS_ D3DRMFOGMODE mode) PURE;
  STDMETHOD(SetSceneFogParams)(THIS_ D3DVALUE start, D3DVALUE end, D3DVALUE density) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD_(D3DRMZBUFFERMODE, GetZbufferMode)(THIS) PURE;
  STDMETHOD(SetMaterialMode)(THIS_ D3DRMMATERIALMODE mode) PURE;
  STDMETHOD(SetOrientation)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) PURE;
  STDMETHOD(SetPosition)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetRotation)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(SetSortMode)(THIS_ D3DRMSORTMODE mode) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(SetVelocity)(THIS_ LPDIRECT3DRMFRAME reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, BOOL with_rotation) PURE;
  STDMETHOD(SetZbufferMode)(THIS_ D3DRMZBUFFERMODE mode) PURE;
  STDMETHOD(Transform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(AddMoveCallback2)(THIS_ D3DRMFRAMEMOVECALLBACK cb, LPVOID arg, DWORD flags) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD_(BOOL, GetBoxEnable)(THIS) PURE;
  STDMETHOD(GetAxes)(THIS_ LPD3DVECTOR dir, LPD3DVECTOR up) PURE;
  STDMETHOD(GetMaterial)(THIS_ LPDIRECT3DRMMATERIAL FAR *material) PURE;
  STDMETHOD_(BOOL, GetInheritAxes)(THIS) PURE;
  STDMETHOD(GetHierarchyBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(SetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(SetBoxEnable)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetAxes)(THIS_ D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) PURE;
  STDMETHOD(SetInheritAxes)(THIS_ BOOL inherit_from_parent) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL material) PURE;
  STDMETHOD(SetQuaternion)(THIS_ LPDIRECT3DRMFRAME reference, D3DRMQUATERNION FAR *q) PURE;
  STDMETHOD(RayPick)(THIS_ LPDIRECT3DRMFRAME reference, LPD3DRMRAY ray, DWORD flags, LPDIRECT3DRMPICKED2ARRAY FAR *return_visuals) PURE;
  STDMETHOD(Save)(THIS_ LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFrame2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFrame2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFrame2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFrame2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMFrame2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMFrame2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMFrame2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMFrame2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMFrame2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMFrame2_AddChild(p, a0) (p)->lpVtbl->AddChild(p, a0)
#define IDirect3DRMFrame2_AddLight(p, a0) (p)->lpVtbl->AddLight(p, a0)
#define IDirect3DRMFrame2_AddMoveCallback(p, a0, a1) (p)->lpVtbl->AddMoveCallback(p, a0, a1)
#define IDirect3DRMFrame2_AddTransform(p, a0, a1) (p)->lpVtbl->AddTransform(p, a0, a1)
#define IDirect3DRMFrame2_AddTranslation(p, a0, a1, a2, a3) (p)->lpVtbl->AddTranslation(p, a0, a1, a2, a3)
#define IDirect3DRMFrame2_AddScale(p, a0, a1, a2, a3) (p)->lpVtbl->AddScale(p, a0, a1, a2, a3)
#define IDirect3DRMFrame2_AddRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->AddRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame2_AddVisual(p, a0) (p)->lpVtbl->AddVisual(p, a0)
#define IDirect3DRMFrame2_GetChildren(p, a0) (p)->lpVtbl->GetChildren(p, a0)
#define IDirect3DRMFrame2_GetColor(p) (p)->lpVtbl->GetColor(p)
#define IDirect3DRMFrame2_GetLights(p, a0) (p)->lpVtbl->GetLights(p, a0)
#define IDirect3DRMFrame2_GetMaterialMode(p) (p)->lpVtbl->GetMaterialMode(p)
#define IDirect3DRMFrame2_GetParent(p, a0) (p)->lpVtbl->GetParent(p, a0)
#define IDirect3DRMFrame2_GetPosition(p, a0, a1) (p)->lpVtbl->GetPosition(p, a0, a1)
#define IDirect3DRMFrame2_GetRotation(p, a0, a1, a2) (p)->lpVtbl->GetRotation(p, a0, a1, a2)
#define IDirect3DRMFrame2_GetScene(p, a0) (p)->lpVtbl->GetScene(p, a0)
#define IDirect3DRMFrame2_GetSortMode(p) (p)->lpVtbl->GetSortMode(p)
#define IDirect3DRMFrame2_GetTexture(p, a0) (p)->lpVtbl->GetTexture(p, a0)
#define IDirect3DRMFrame2_GetTransform(p, a0) (p)->lpVtbl->GetTransform(p, a0)
#define IDirect3DRMFrame2_GetVelocity(p, a0, a1, a2) (p)->lpVtbl->GetVelocity(p, a0, a1, a2)
#define IDirect3DRMFrame2_GetOrientation(p, a0, a1, a2) (p)->lpVtbl->GetOrientation(p, a0, a1, a2)
#define IDirect3DRMFrame2_GetVisuals(p, a0) (p)->lpVtbl->GetVisuals(p, a0)
#define IDirect3DRMFrame2_GetTextureTopology(p, a0, a1) (p)->lpVtbl->GetTextureTopology(p, a0, a1)
#define IDirect3DRMFrame2_InverseTransform(p, a0, a1) (p)->lpVtbl->InverseTransform(p, a0, a1)
#define IDirect3DRMFrame2_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame2_LookAt(p, a0, a1, a2) (p)->lpVtbl->LookAt(p, a0, a1, a2)
#define IDirect3DRMFrame2_Move(p, a0) (p)->lpVtbl->Move(p, a0)
#define IDirect3DRMFrame2_DeleteChild(p, a0) (p)->lpVtbl->DeleteChild(p, a0)
#define IDirect3DRMFrame2_DeleteLight(p, a0) (p)->lpVtbl->DeleteLight(p, a0)
#define IDirect3DRMFrame2_DeleteMoveCallback(p, a0, a1) (p)->lpVtbl->DeleteMoveCallback(p, a0, a1)
#define IDirect3DRMFrame2_DeleteVisual(p, a0) (p)->lpVtbl->DeleteVisual(p, a0)
#define IDirect3DRMFrame2_GetSceneBackground(p) (p)->lpVtbl->GetSceneBackground(p)
#define IDirect3DRMFrame2_GetSceneBackgroundDepth(p, a0) (p)->lpVtbl->GetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame2_GetSceneFogColor(p) (p)->lpVtbl->GetSceneFogColor(p)
#define IDirect3DRMFrame2_GetSceneFogEnable(p) (p)->lpVtbl->GetSceneFogEnable(p)
#define IDirect3DRMFrame2_GetSceneFogMode(p) (p)->lpVtbl->GetSceneFogMode(p)
#define IDirect3DRMFrame2_GetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->GetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame2_SetSceneBackground(p, a0) (p)->lpVtbl->SetSceneBackground(p, a0)
#define IDirect3DRMFrame2_SetSceneBackgroundRGB(p, a0, a1, a2) (p)->lpVtbl->SetSceneBackgroundRGB(p, a0, a1, a2)
#define IDirect3DRMFrame2_SetSceneBackgroundDepth(p, a0) (p)->lpVtbl->SetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame2_SetSceneBackgroundImage(p, a0) (p)->lpVtbl->SetSceneBackgroundImage(p, a0)
#define IDirect3DRMFrame2_SetSceneFogEnable(p, a0) (p)->lpVtbl->SetSceneFogEnable(p, a0)
#define IDirect3DRMFrame2_SetSceneFogColor(p, a0) (p)->lpVtbl->SetSceneFogColor(p, a0)
#define IDirect3DRMFrame2_SetSceneFogMode(p, a0) (p)->lpVtbl->SetSceneFogMode(p, a0)
#define IDirect3DRMFrame2_SetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->SetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame2_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMFrame2_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMFrame2_GetZbufferMode(p) (p)->lpVtbl->GetZbufferMode(p)
#define IDirect3DRMFrame2_SetMaterialMode(p, a0) (p)->lpVtbl->SetMaterialMode(p, a0)
#define IDirect3DRMFrame2_SetOrientation(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->SetOrientation(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRMFrame2_SetPosition(p, a0, a1, a2, a3) (p)->lpVtbl->SetPosition(p, a0, a1, a2, a3)
#define IDirect3DRMFrame2_SetRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame2_SetSortMode(p, a0) (p)->lpVtbl->SetSortMode(p, a0)
#define IDirect3DRMFrame2_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMFrame2_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMFrame2_SetVelocity(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetVelocity(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame2_SetZbufferMode(p, a0) (p)->lpVtbl->SetZbufferMode(p, a0)
#define IDirect3DRMFrame2_Transform(p, a0, a1) (p)->lpVtbl->Transform(p, a0, a1)
#define IDirect3DRMFrame2_AddMoveCallback2(p, a0, a1, a2) (p)->lpVtbl->AddMoveCallback2(p, a0, a1, a2)
#define IDirect3DRMFrame2_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMFrame2_GetBoxEnable(p) (p)->lpVtbl->GetBoxEnable(p)
#define IDirect3DRMFrame2_GetAxes(p, a0, a1) (p)->lpVtbl->GetAxes(p, a0, a1)
#define IDirect3DRMFrame2_GetMaterial(p, a0) (p)->lpVtbl->GetMaterial(p, a0)
#define IDirect3DRMFrame2_GetInheritAxes(p) (p)->lpVtbl->GetInheritAxes(p)
#define IDirect3DRMFrame2_GetHierarchyBox(p, a0) (p)->lpVtbl->GetHierarchyBox(p, a0)
#define IDirect3DRMFrame2_SetBox(p, a0) (p)->lpVtbl->SetBox(p, a0)
#define IDirect3DRMFrame2_SetBoxEnable(p, a0) (p)->lpVtbl->SetBoxEnable(p, a0)
#define IDirect3DRMFrame2_SetAxes(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->SetAxes(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMFrame2_SetInheritAxes(p, a0) (p)->lpVtbl->SetInheritAxes(p, a0)
#define IDirect3DRMFrame2_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMFrame2_SetQuaternion(p, a0, a1) (p)->lpVtbl->SetQuaternion(p, a0, a1)
#define IDirect3DRMFrame2_RayPick(p, a0, a1, a2, a3) (p)->lpVtbl->RayPick(p, a0, a1, a2, a3)
#define IDirect3DRMFrame2_Save(p, a0, a1, a2) (p)->lpVtbl->Save(p, a0, a1, a2)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFrame3
DECLARE_INTERFACE_(IDirect3DRMFrame3, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddChild)(THIS_ LPDIRECT3DRMFRAME3 child) PURE;
  STDMETHOD(AddLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(AddMoveCallback)(THIS_ D3DRMFRAME3MOVECALLBACK cb, LPVOID arg, DWORD flags) PURE;
  STDMETHOD(AddTransform)(THIS_ D3DRMCOMBINETYPE type, D3DRMMATRIX4D matrix) PURE;
  STDMETHOD(AddTranslation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddScale)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(AddRotation)(THIS_ D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(AddVisual)(THIS_ LPUNKNOWN visual) PURE;
  STDMETHOD(GetChildren)(THIS_ LPDIRECT3DRMFRAMEARRAY FAR *children) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
  STDMETHOD(GetLights)(THIS_ LPDIRECT3DRMLIGHTARRAY FAR *lights) PURE;
  STDMETHOD_(D3DRMMATERIALMODE, GetMaterialMode)(THIS) PURE;
  STDMETHOD(GetParent)(THIS_ LPDIRECT3DRMFRAME3 FAR *parent) PURE;
  STDMETHOD(GetPosition)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR return_position) PURE;
  STDMETHOD(GetRotation)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR axis, LPD3DVALUE return_theta) PURE;
  STDMETHOD(GetScene)(THIS_ LPDIRECT3DRMFRAME3 FAR *scene) PURE;
  STDMETHOD_(D3DRMSORTMODE, GetSortMode)(THIS) PURE;
  STDMETHOD(GetTexture)(THIS_ LPDIRECT3DRMTEXTURE3 FAR *tex) PURE;
  STDMETHOD(GetTransform)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DRMMATRIX4D return_matrix) PURE;
  STDMETHOD(GetVelocity)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR return_velocity, BOOL with_rotation) PURE;
  STDMETHOD(GetOrientation)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR dir, LPD3DVECTOR up) PURE;
  STDMETHOD(GetVisuals)(THIS_ LPDWORD count, LPUNKNOWN FAR *visuals) PURE;
  STDMETHOD(InverseTransform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(LookAt)(THIS_ LPDIRECT3DRMFRAME3 target, LPDIRECT3DRMFRAME3 reference, D3DRMFRAMECONSTRAINT constraint) PURE;
  STDMETHOD(Move)(THIS_ D3DVALUE delta) PURE;
  STDMETHOD(DeleteChild)(THIS_ LPDIRECT3DRMFRAME3 child) PURE;
  STDMETHOD(DeleteLight)(THIS_ LPDIRECT3DRMLIGHT light) PURE;
  STDMETHOD(DeleteMoveCallback)(THIS_ D3DRMFRAME3MOVECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteVisual)(THIS_ LPUNKNOWN visual) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneBackground)(THIS) PURE;
  STDMETHOD(GetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE FAR *surface) PURE;
  STDMETHOD_(D3DCOLOR, GetSceneFogColor)(THIS) PURE;
  STDMETHOD_(BOOL, GetSceneFogEnable)(THIS) PURE;
  STDMETHOD_(D3DRMFOGMODE, GetSceneFogMode)(THIS) PURE;
  STDMETHOD(GetSceneFogParams)(THIS_ D3DVALUE FAR *return_start, D3DVALUE FAR *return_end, D3DVALUE FAR *return_density) PURE;
  STDMETHOD(SetSceneBackground)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneBackgroundRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetSceneBackgroundDepth)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(SetSceneBackgroundImage)(THIS_ LPDIRECT3DRMTEXTURE3 texture) PURE;
  STDMETHOD(SetSceneFogEnable)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetSceneFogColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetSceneFogMode)(THIS_ D3DRMFOGMODE mode) PURE;
  STDMETHOD(SetSceneFogParams)(THIS_ D3DVALUE start, D3DVALUE end, D3DVALUE density) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD_(D3DRMZBUFFERMODE, GetZbufferMode)(THIS) PURE;
  STDMETHOD(SetMaterialMode)(THIS_ D3DRMMATERIALMODE mode) PURE;
  STDMETHOD(SetOrientation)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) PURE;
  STDMETHOD(SetPosition)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetRotation)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) PURE;
  STDMETHOD(SetSortMode)(THIS_ D3DRMSORTMODE mode) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE3 texture) PURE;
  STDMETHOD(SetVelocity)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, BOOL with_rotation) PURE;
  STDMETHOD(SetZbufferMode)(THIS_ D3DRMZBUFFERMODE mode) PURE;
  STDMETHOD(Transform)(THIS_ D3DVECTOR FAR *d, D3DVECTOR FAR *s) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD_(BOOL, GetBoxEnable)(THIS) PURE;
  STDMETHOD(GetAxes)(THIS_ LPD3DVECTOR dir, LPD3DVECTOR up) PURE;
  STDMETHOD(GetMaterial)(THIS_ LPDIRECT3DRMMATERIAL2 FAR *material) PURE;
  STDMETHOD_(BOOL, GetInheritAxes)(THIS) PURE;
  STDMETHOD(GetHierarchyBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(SetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(SetBoxEnable)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetAxes)(THIS_ D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) PURE;
  STDMETHOD(SetInheritAxes)(THIS_ BOOL inherit_from_parent) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL2 material) PURE;
  STDMETHOD(SetQuaternion)(THIS_ LPDIRECT3DRMFRAME3 reference, D3DRMQUATERNION FAR *q) PURE;
  STDMETHOD(RayPick)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DRMRAY ray, DWORD flags, LPDIRECT3DRMPICKED2ARRAY FAR *return_visuals) PURE;
  STDMETHOD(Save)(THIS_ LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags) PURE;
  STDMETHOD(TransformVectors)(THIS_ LPDIRECT3DRMFRAME3 reference, DWORD num, LPD3DVECTOR dst, LPD3DVECTOR src) PURE;
  STDMETHOD(InverseTransformVectors)(THIS_ LPDIRECT3DRMFRAME3 reference, DWORD num, LPD3DVECTOR dst, LPD3DVECTOR src) PURE;
  STDMETHOD(SetTraversalOptions)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetTraversalOptions)(THIS_ LPDWORD flags) PURE;
  STDMETHOD(SetSceneFogMethod)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetSceneFogMethod)(THIS_ LPDWORD flags) PURE;
  STDMETHOD(SetMaterialOverride)(THIS_ LPD3DRMMATERIALOVERRIDE override) PURE;
  STDMETHOD(GetMaterialOverride)(THIS_ LPD3DRMMATERIALOVERRIDE override) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFrame3_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFrame3_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFrame3_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFrame3_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMFrame3_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame3_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMFrame3_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMFrame3_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMFrame3_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMFrame3_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMFrame3_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMFrame3_AddChild(p, a0) (p)->lpVtbl->AddChild(p, a0)
#define IDirect3DRMFrame3_AddLight(p, a0) (p)->lpVtbl->AddLight(p, a0)
#define IDirect3DRMFrame3_AddMoveCallback(p, a0, a1, a2) (p)->lpVtbl->AddMoveCallback(p, a0, a1, a2)
#define IDirect3DRMFrame3_AddTransform(p, a0, a1) (p)->lpVtbl->AddTransform(p, a0, a1)
#define IDirect3DRMFrame3_AddTranslation(p, a0, a1, a2, a3) (p)->lpVtbl->AddTranslation(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_AddScale(p, a0, a1, a2, a3) (p)->lpVtbl->AddScale(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_AddRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->AddRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame3_AddVisual(p, a0) (p)->lpVtbl->AddVisual(p, a0)
#define IDirect3DRMFrame3_GetChildren(p, a0) (p)->lpVtbl->GetChildren(p, a0)
#define IDirect3DRMFrame3_GetColor(p) (p)->lpVtbl->GetColor(p)
#define IDirect3DRMFrame3_GetLights(p, a0) (p)->lpVtbl->GetLights(p, a0)
#define IDirect3DRMFrame3_GetMaterialMode(p) (p)->lpVtbl->GetMaterialMode(p)
#define IDirect3DRMFrame3_GetParent(p, a0) (p)->lpVtbl->GetParent(p, a0)
#define IDirect3DRMFrame3_GetPosition(p, a0, a1) (p)->lpVtbl->GetPosition(p, a0, a1)
#define IDirect3DRMFrame3_GetRotation(p, a0, a1, a2) (p)->lpVtbl->GetRotation(p, a0, a1, a2)
#define IDirect3DRMFrame3_GetScene(p, a0) (p)->lpVtbl->GetScene(p, a0)
#define IDirect3DRMFrame3_GetSortMode(p) (p)->lpVtbl->GetSortMode(p)
#define IDirect3DRMFrame3_GetTexture(p, a0) (p)->lpVtbl->GetTexture(p, a0)
#define IDirect3DRMFrame3_GetTransform(p, a0, a1) (p)->lpVtbl->GetTransform(p, a0, a1)
#define IDirect3DRMFrame3_GetVelocity(p, a0, a1, a2) (p)->lpVtbl->GetVelocity(p, a0, a1, a2)
#define IDirect3DRMFrame3_GetOrientation(p, a0, a1, a2) (p)->lpVtbl->GetOrientation(p, a0, a1, a2)
#define IDirect3DRMFrame3_GetVisuals(p, a0, a1) (p)->lpVtbl->GetVisuals(p, a0, a1)
#define IDirect3DRMFrame3_InverseTransform(p, a0, a1) (p)->lpVtbl->InverseTransform(p, a0, a1)
#define IDirect3DRMFrame3_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame3_LookAt(p, a0, a1, a2) (p)->lpVtbl->LookAt(p, a0, a1, a2)
#define IDirect3DRMFrame3_Move(p, a0) (p)->lpVtbl->Move(p, a0)
#define IDirect3DRMFrame3_DeleteChild(p, a0) (p)->lpVtbl->DeleteChild(p, a0)
#define IDirect3DRMFrame3_DeleteLight(p, a0) (p)->lpVtbl->DeleteLight(p, a0)
#define IDirect3DRMFrame3_DeleteMoveCallback(p, a0, a1) (p)->lpVtbl->DeleteMoveCallback(p, a0, a1)
#define IDirect3DRMFrame3_DeleteVisual(p, a0) (p)->lpVtbl->DeleteVisual(p, a0)
#define IDirect3DRMFrame3_GetSceneBackground(p) (p)->lpVtbl->GetSceneBackground(p)
#define IDirect3DRMFrame3_GetSceneBackgroundDepth(p, a0) (p)->lpVtbl->GetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame3_GetSceneFogColor(p) (p)->lpVtbl->GetSceneFogColor(p)
#define IDirect3DRMFrame3_GetSceneFogEnable(p) (p)->lpVtbl->GetSceneFogEnable(p)
#define IDirect3DRMFrame3_GetSceneFogMode(p) (p)->lpVtbl->GetSceneFogMode(p)
#define IDirect3DRMFrame3_GetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->GetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame3_SetSceneBackground(p, a0) (p)->lpVtbl->SetSceneBackground(p, a0)
#define IDirect3DRMFrame3_SetSceneBackgroundRGB(p, a0, a1, a2) (p)->lpVtbl->SetSceneBackgroundRGB(p, a0, a1, a2)
#define IDirect3DRMFrame3_SetSceneBackgroundDepth(p, a0) (p)->lpVtbl->SetSceneBackgroundDepth(p, a0)
#define IDirect3DRMFrame3_SetSceneBackgroundImage(p, a0) (p)->lpVtbl->SetSceneBackgroundImage(p, a0)
#define IDirect3DRMFrame3_SetSceneFogEnable(p, a0) (p)->lpVtbl->SetSceneFogEnable(p, a0)
#define IDirect3DRMFrame3_SetSceneFogColor(p, a0) (p)->lpVtbl->SetSceneFogColor(p, a0)
#define IDirect3DRMFrame3_SetSceneFogMode(p, a0) (p)->lpVtbl->SetSceneFogMode(p, a0)
#define IDirect3DRMFrame3_SetSceneFogParams(p, a0, a1, a2) (p)->lpVtbl->SetSceneFogParams(p, a0, a1, a2)
#define IDirect3DRMFrame3_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMFrame3_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMFrame3_GetZbufferMode(p) (p)->lpVtbl->GetZbufferMode(p)
#define IDirect3DRMFrame3_SetMaterialMode(p, a0) (p)->lpVtbl->SetMaterialMode(p, a0)
#define IDirect3DRMFrame3_SetOrientation(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->SetOrientation(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRMFrame3_SetPosition(p, a0, a1, a2, a3) (p)->lpVtbl->SetPosition(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_SetRotation(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetRotation(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame3_SetSortMode(p, a0) (p)->lpVtbl->SetSortMode(p, a0)
#define IDirect3DRMFrame3_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMFrame3_SetVelocity(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetVelocity(p, a0, a1, a2, a3, a4)
#define IDirect3DRMFrame3_SetZbufferMode(p, a0) (p)->lpVtbl->SetZbufferMode(p, a0)
#define IDirect3DRMFrame3_Transform(p, a0, a1) (p)->lpVtbl->Transform(p, a0, a1)
#define IDirect3DRMFrame3_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMFrame3_GetBoxEnable(p) (p)->lpVtbl->GetBoxEnable(p)
#define IDirect3DRMFrame3_GetAxes(p, a0, a1) (p)->lpVtbl->GetAxes(p, a0, a1)
#define IDirect3DRMFrame3_GetMaterial(p, a0) (p)->lpVtbl->GetMaterial(p, a0)
#define IDirect3DRMFrame3_GetInheritAxes(p) (p)->lpVtbl->GetInheritAxes(p)
#define IDirect3DRMFrame3_GetHierarchyBox(p, a0) (p)->lpVtbl->GetHierarchyBox(p, a0)
#define IDirect3DRMFrame3_SetBox(p, a0) (p)->lpVtbl->SetBox(p, a0)
#define IDirect3DRMFrame3_SetBoxEnable(p, a0) (p)->lpVtbl->SetBoxEnable(p, a0)
#define IDirect3DRMFrame3_SetAxes(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->SetAxes(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMFrame3_SetInheritAxes(p, a0) (p)->lpVtbl->SetInheritAxes(p, a0)
#define IDirect3DRMFrame3_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMFrame3_SetQuaternion(p, a0, a1) (p)->lpVtbl->SetQuaternion(p, a0, a1)
#define IDirect3DRMFrame3_RayPick(p, a0, a1, a2, a3) (p)->lpVtbl->RayPick(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_Save(p, a0, a1, a2) (p)->lpVtbl->Save(p, a0, a1, a2)
#define IDirect3DRMFrame3_TransformVectors(p, a0, a1, a2, a3) (p)->lpVtbl->TransformVectors(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_InverseTransformVectors(p, a0, a1, a2, a3) (p)->lpVtbl->InverseTransformVectors(p, a0, a1, a2, a3)
#define IDirect3DRMFrame3_SetTraversalOptions(p, a0) (p)->lpVtbl->SetTraversalOptions(p, a0)
#define IDirect3DRMFrame3_GetTraversalOptions(p, a0) (p)->lpVtbl->GetTraversalOptions(p, a0)
#define IDirect3DRMFrame3_SetSceneFogMethod(p, a0) (p)->lpVtbl->SetSceneFogMethod(p, a0)
#define IDirect3DRMFrame3_GetSceneFogMethod(p, a0) (p)->lpVtbl->GetSceneFogMethod(p, a0)
#define IDirect3DRMFrame3_SetMaterialOverride(p, a0) (p)->lpVtbl->SetMaterialOverride(p, a0)
#define IDirect3DRMFrame3_GetMaterialOverride(p, a0) (p)->lpVtbl->GetMaterialOverride(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMesh
DECLARE_INTERFACE_(IDirect3DRMMesh, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Scale)(THIS_ D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(Translate)(THIS_ D3DVALUE tx, D3DVALUE ty, D3DVALUE tz) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(AddGroup)(THIS_ unsigned vertex_count, unsigned face_count, unsigned vertex_per_face, unsigned FAR *face_data, D3DRMGROUPINDEX FAR *return_id) PURE;
  STDMETHOD(SetVertices)(THIS_ D3DRMGROUPINDEX id, unsigned index, unsigned count, D3DRMVERTEX FAR *values) PURE;
  STDMETHOD(SetGroupColor)(THIS_ D3DRMGROUPINDEX id, D3DCOLOR value) PURE;
  STDMETHOD(SetGroupColorRGB)(THIS_ D3DRMGROUPINDEX id, D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetGroupMapping)(THIS_ D3DRMGROUPINDEX id, D3DRMMAPPING value) PURE;
  STDMETHOD(SetGroupQuality)(THIS_ D3DRMGROUPINDEX id, D3DRMRENDERQUALITY value) PURE;
  STDMETHOD(SetGroupMaterial)(THIS_ D3DRMGROUPINDEX id, LPDIRECT3DRMMATERIAL value) PURE;
  STDMETHOD(SetGroupTexture)(THIS_ D3DRMGROUPINDEX id, LPDIRECT3DRMTEXTURE value) PURE;
  STDMETHOD_(unsigned, GetGroupCount)(THIS) PURE;
  STDMETHOD(GetGroup)(THIS_ D3DRMGROUPINDEX id, unsigned FAR *vertex_count, unsigned FAR *face_count, unsigned FAR *vertex_per_face, DWORD FAR *face_data_size, unsigned FAR *face_data) PURE;
  STDMETHOD(GetVertices)(THIS_ D3DRMGROUPINDEX id, DWORD index, DWORD count, D3DRMVERTEX FAR *returnPtr) PURE;
  STDMETHOD_(D3DCOLOR, GetGroupColor)(THIS_ D3DRMGROUPINDEX id) PURE;
  STDMETHOD_(D3DRMMAPPING, GetGroupMapping)(THIS_ D3DRMGROUPINDEX id) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetGroupQuality)(THIS_ D3DRMGROUPINDEX id) PURE;
  STDMETHOD(GetGroupMaterial)(THIS_ D3DRMGROUPINDEX id, LPDIRECT3DRMMATERIAL FAR *returnPtr) PURE;
  STDMETHOD(GetGroupTexture)(THIS_ D3DRMGROUPINDEX id, LPDIRECT3DRMTEXTURE FAR *returnPtr) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMesh_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMesh_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMesh_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMesh_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMesh_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMesh_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMesh_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMesh_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMesh_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMesh_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMesh_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMesh_Scale(p, a0, a1, a2) (p)->lpVtbl->Scale(p, a0, a1, a2)
#define IDirect3DRMMesh_Translate(p, a0, a1, a2) (p)->lpVtbl->Translate(p, a0, a1, a2)
#define IDirect3DRMMesh_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMMesh_AddGroup(p, a0, a1, a2, a3, a4) (p)->lpVtbl->AddGroup(p, a0, a1, a2, a3, a4)
#define IDirect3DRMMesh_SetVertices(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertices(p, a0, a1, a2, a3)
#define IDirect3DRMMesh_SetGroupColor(p, a0, a1) (p)->lpVtbl->SetGroupColor(p, a0, a1)
#define IDirect3DRMMesh_SetGroupColorRGB(p, a0, a1, a2, a3) (p)->lpVtbl->SetGroupColorRGB(p, a0, a1, a2, a3)
#define IDirect3DRMMesh_SetGroupMapping(p, a0, a1) (p)->lpVtbl->SetGroupMapping(p, a0, a1)
#define IDirect3DRMMesh_SetGroupQuality(p, a0, a1) (p)->lpVtbl->SetGroupQuality(p, a0, a1)
#define IDirect3DRMMesh_SetGroupMaterial(p, a0, a1) (p)->lpVtbl->SetGroupMaterial(p, a0, a1)
#define IDirect3DRMMesh_SetGroupTexture(p, a0, a1) (p)->lpVtbl->SetGroupTexture(p, a0, a1)
#define IDirect3DRMMesh_GetGroupCount(p) (p)->lpVtbl->GetGroupCount(p)
#define IDirect3DRMMesh_GetGroup(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->GetGroup(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMesh_GetVertices(p, a0, a1, a2, a3) (p)->lpVtbl->GetVertices(p, a0, a1, a2, a3)
#define IDirect3DRMMesh_GetGroupColor(p, a0) (p)->lpVtbl->GetGroupColor(p, a0)
#define IDirect3DRMMesh_GetGroupMapping(p, a0) (p)->lpVtbl->GetGroupMapping(p, a0)
#define IDirect3DRMMesh_GetGroupQuality(p, a0) (p)->lpVtbl->GetGroupQuality(p, a0)
#define IDirect3DRMMesh_GetGroupMaterial(p, a0, a1) (p)->lpVtbl->GetGroupMaterial(p, a0, a1)
#define IDirect3DRMMesh_GetGroupTexture(p, a0, a1) (p)->lpVtbl->GetGroupTexture(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMeshBuilder
DECLARE_INTERFACE_(IDirect3DRMMeshBuilder, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Save)(THIS_ LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags) PURE;
  STDMETHOD(Scale)(THIS_ D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(Translate)(THIS_ D3DVALUE tx, D3DVALUE ty, D3DVALUE tz) PURE;
  STDMETHOD(SetColorSource)(THIS_ D3DRMCOLORSOURCE source) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(GenerateNormals)(THIS) PURE;
  STDMETHOD_(D3DRMCOLORSOURCE, GetColorSource)(THIS) PURE;
  STDMETHOD(AddMesh)(THIS_ LPDIRECT3DRMMESH mesh) PURE;
  STDMETHOD(AddMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER mesh_builder) PURE;
  STDMETHOD(AddFrame)(THIS_ LPDIRECT3DRMFRAME frame) PURE;
  STDMETHOD(AddFace)(THIS_ LPDIRECT3DRMFACE face) PURE;
  STDMETHOD(AddFaces)(THIS_ DWORD vertex_count, D3DVECTOR FAR *vertices, DWORD normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data, LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(ReserveSpace)(THIS_ DWORD vertex_count, DWORD normal_count, DWORD face_count) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL material) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetPerspective)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetVertex)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetNormal)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetTextureCoordinates)(THIS_ DWORD index, D3DVALUE u, D3DVALUE v) PURE;
  STDMETHOD(SetVertexColor)(THIS_ DWORD index, D3DCOLOR color) PURE;
  STDMETHOD(SetVertexColorRGB)(THIS_ DWORD index, D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(GetFaces)(THIS_ LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(GetVertices)(THIS_ DWORD FAR *vertex_count, D3DVECTOR FAR *vertices, DWORD FAR *normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data_size, DWORD FAR *face_data) PURE;
  STDMETHOD(GetTextureCoordinates)(THIS_ DWORD index, D3DVALUE FAR *u, D3DVALUE FAR *v) PURE;
  STDMETHOD_(int, AddVertex)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD_(int, AddNormal)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE FAR *face) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(BOOL, GetPerspective)(THIS) PURE;
  STDMETHOD_(int, GetFaceCount)(THIS) PURE;
  STDMETHOD_(int, GetVertexCount)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetVertexColor)(THIS_ DWORD index) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMeshBuilder_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMeshBuilder_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMeshBuilder_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMeshBuilder_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMeshBuilder_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMeshBuilder_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMeshBuilder_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMeshBuilder_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMeshBuilder_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMMeshBuilder_Save(p, a0, a1, a2) (p)->lpVtbl->Save(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_Scale(p, a0, a1, a2) (p)->lpVtbl->Scale(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_Translate(p, a0, a1, a2) (p)->lpVtbl->Translate(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_SetColorSource(p, a0) (p)->lpVtbl->SetColorSource(p, a0)
#define IDirect3DRMMeshBuilder_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMMeshBuilder_GenerateNormals(p) (p)->lpVtbl->GenerateNormals(p)
#define IDirect3DRMMeshBuilder_GetColorSource(p) (p)->lpVtbl->GetColorSource(p)
#define IDirect3DRMMeshBuilder_AddMesh(p, a0) (p)->lpVtbl->AddMesh(p, a0)
#define IDirect3DRMMeshBuilder_AddMeshBuilder(p, a0) (p)->lpVtbl->AddMeshBuilder(p, a0)
#define IDirect3DRMMeshBuilder_AddFrame(p, a0) (p)->lpVtbl->AddFrame(p, a0)
#define IDirect3DRMMeshBuilder_AddFace(p, a0) (p)->lpVtbl->AddFace(p, a0)
#define IDirect3DRMMeshBuilder_AddFaces(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->AddFaces(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder_ReserveSpace(p, a0, a1, a2) (p)->lpVtbl->ReserveSpace(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMMeshBuilder_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMMeshBuilder_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMMeshBuilder_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMMeshBuilder_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMMeshBuilder_SetPerspective(p, a0) (p)->lpVtbl->SetPerspective(p, a0)
#define IDirect3DRMMeshBuilder_SetVertex(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertex(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder_SetNormal(p, a0, a1, a2, a3) (p)->lpVtbl->SetNormal(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder_SetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->SetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_SetVertexColor(p, a0, a1) (p)->lpVtbl->SetVertexColor(p, a0, a1)
#define IDirect3DRMMeshBuilder_SetVertexColorRGB(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertexColorRGB(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder_GetFaces(p, a0) (p)->lpVtbl->GetFaces(p, a0)
#define IDirect3DRMMeshBuilder_GetVertices(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->GetVertices(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder_GetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->GetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_AddVertex(p, a0, a1, a2) (p)->lpVtbl->AddVertex(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_AddNormal(p, a0, a1, a2) (p)->lpVtbl->AddNormal(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRMMeshBuilder_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMMeshBuilder_GetPerspective(p) (p)->lpVtbl->GetPerspective(p)
#define IDirect3DRMMeshBuilder_GetFaceCount(p) (p)->lpVtbl->GetFaceCount(p)
#define IDirect3DRMMeshBuilder_GetVertexCount(p) (p)->lpVtbl->GetVertexCount(p)
#define IDirect3DRMMeshBuilder_GetVertexColor(p, a0) (p)->lpVtbl->GetVertexColor(p, a0)
#define IDirect3DRMMeshBuilder_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMeshBuilder2
DECLARE_INTERFACE_(IDirect3DRMMeshBuilder2, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Save)(THIS_ LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags) PURE;
  STDMETHOD(Scale)(THIS_ D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(Translate)(THIS_ D3DVALUE tx, D3DVALUE ty, D3DVALUE tz) PURE;
  STDMETHOD(SetColorSource)(THIS_ D3DRMCOLORSOURCE source) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(GenerateNormals)(THIS) PURE;
  STDMETHOD_(D3DRMCOLORSOURCE, GetColorSource)(THIS) PURE;
  STDMETHOD(AddMesh)(THIS_ LPDIRECT3DRMMESH mesh) PURE;
  STDMETHOD(AddMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER mesh_builder) PURE;
  STDMETHOD(AddFrame)(THIS_ LPDIRECT3DRMFRAME frame) PURE;
  STDMETHOD(AddFace)(THIS_ LPDIRECT3DRMFACE face) PURE;
  STDMETHOD(AddFaces)(THIS_ DWORD vertex_count, D3DVECTOR FAR *vertices, DWORD normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data, LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(ReserveSpace)(THIS_ DWORD vertex_count, DWORD normal_count, DWORD face_count) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL material) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetPerspective)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetVertex)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetNormal)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetTextureCoordinates)(THIS_ DWORD index, D3DVALUE u, D3DVALUE v) PURE;
  STDMETHOD(SetVertexColor)(THIS_ DWORD index, D3DCOLOR color) PURE;
  STDMETHOD(SetVertexColorRGB)(THIS_ DWORD index, D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(GetFaces)(THIS_ LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(GetVertices)(THIS_ DWORD FAR *vertex_count, D3DVECTOR FAR *vertices, DWORD FAR *normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data_size, DWORD FAR *face_data) PURE;
  STDMETHOD(GetTextureCoordinates)(THIS_ DWORD index, D3DVALUE FAR *u, D3DVALUE FAR *v) PURE;
  STDMETHOD_(int, AddVertex)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD_(int, AddNormal)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE FAR *face) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(BOOL, GetPerspective)(THIS) PURE;
  STDMETHOD_(int, GetFaceCount)(THIS) PURE;
  STDMETHOD_(int, GetVertexCount)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetVertexColor)(THIS_ DWORD index) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(GenerateNormals2)(THIS_ D3DVALUE crease, DWORD flags) PURE;
  STDMETHOD(GetFace)(THIS_ DWORD index, LPDIRECT3DRMFACE FAR *face) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMeshBuilder2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMeshBuilder2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMeshBuilder2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMeshBuilder2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMeshBuilder2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMeshBuilder2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMeshBuilder2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMeshBuilder2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMeshBuilder2_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMMeshBuilder2_Save(p, a0, a1, a2) (p)->lpVtbl->Save(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_Scale(p, a0, a1, a2) (p)->lpVtbl->Scale(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_Translate(p, a0, a1, a2) (p)->lpVtbl->Translate(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_SetColorSource(p, a0) (p)->lpVtbl->SetColorSource(p, a0)
#define IDirect3DRMMeshBuilder2_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMMeshBuilder2_GenerateNormals(p) (p)->lpVtbl->GenerateNormals(p)
#define IDirect3DRMMeshBuilder2_GetColorSource(p) (p)->lpVtbl->GetColorSource(p)
#define IDirect3DRMMeshBuilder2_AddMesh(p, a0) (p)->lpVtbl->AddMesh(p, a0)
#define IDirect3DRMMeshBuilder2_AddMeshBuilder(p, a0) (p)->lpVtbl->AddMeshBuilder(p, a0)
#define IDirect3DRMMeshBuilder2_AddFrame(p, a0) (p)->lpVtbl->AddFrame(p, a0)
#define IDirect3DRMMeshBuilder2_AddFace(p, a0) (p)->lpVtbl->AddFace(p, a0)
#define IDirect3DRMMeshBuilder2_AddFaces(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->AddFaces(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder2_ReserveSpace(p, a0, a1, a2) (p)->lpVtbl->ReserveSpace(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMMeshBuilder2_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMMeshBuilder2_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMMeshBuilder2_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMMeshBuilder2_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMMeshBuilder2_SetPerspective(p, a0) (p)->lpVtbl->SetPerspective(p, a0)
#define IDirect3DRMMeshBuilder2_SetVertex(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertex(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder2_SetNormal(p, a0, a1, a2, a3) (p)->lpVtbl->SetNormal(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder2_SetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->SetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_SetVertexColor(p, a0, a1) (p)->lpVtbl->SetVertexColor(p, a0, a1)
#define IDirect3DRMMeshBuilder2_SetVertexColorRGB(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertexColorRGB(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder2_GetFaces(p, a0) (p)->lpVtbl->GetFaces(p, a0)
#define IDirect3DRMMeshBuilder2_GetVertices(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->GetVertices(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder2_GetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->GetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_AddVertex(p, a0, a1, a2) (p)->lpVtbl->AddVertex(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_AddNormal(p, a0, a1, a2) (p)->lpVtbl->AddNormal(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder2_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRMMeshBuilder2_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMMeshBuilder2_GetPerspective(p) (p)->lpVtbl->GetPerspective(p)
#define IDirect3DRMMeshBuilder2_GetFaceCount(p) (p)->lpVtbl->GetFaceCount(p)
#define IDirect3DRMMeshBuilder2_GetVertexCount(p) (p)->lpVtbl->GetVertexCount(p)
#define IDirect3DRMMeshBuilder2_GetVertexColor(p, a0) (p)->lpVtbl->GetVertexColor(p, a0)
#define IDirect3DRMMeshBuilder2_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRMMeshBuilder2_GenerateNormals2(p, a0, a1) (p)->lpVtbl->GenerateNormals2(p, a0, a1)
#define IDirect3DRMMeshBuilder2_GetFace(p, a0, a1) (p)->lpVtbl->GetFace(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMeshBuilder3
DECLARE_INTERFACE_(IDirect3DRMMeshBuilder3, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Save)(THIS_ LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags) PURE;
  STDMETHOD(Scale)(THIS_ D3DVALUE sx, D3DVALUE sy, D3DVALUE sz) PURE;
  STDMETHOD(Translate)(THIS_ D3DVALUE tx, D3DVALUE ty, D3DVALUE tz) PURE;
  STDMETHOD(SetColorSource)(THIS_ D3DRMCOLORSOURCE source) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(GenerateNormals)(THIS_ D3DVALUE crease, DWORD flags) PURE;
  STDMETHOD_(D3DRMCOLORSOURCE, GetColorSource)(THIS) PURE;
  STDMETHOD(AddMesh)(THIS_ LPDIRECT3DRMMESH mesh) PURE;
  STDMETHOD(AddMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER3 mesh_builder, DWORD flags) PURE;
  STDMETHOD(AddFrame)(THIS_ LPDIRECT3DRMFRAME3 frame) PURE;
  STDMETHOD(AddFace)(THIS_ LPDIRECT3DRMFACE2 face) PURE;
  STDMETHOD(AddFaces)(THIS_ DWORD vertex_count, D3DVECTOR FAR *vertices, DWORD normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data, LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(ReserveSpace)(THIS_ DWORD vertex_count, DWORD normal_count, DWORD face_count) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE3 texture) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL2 material) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(SetPerspective)(THIS_ BOOL enable) PURE;
  STDMETHOD(SetVertex)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetNormal)(THIS_ DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(SetTextureCoordinates)(THIS_ DWORD index, D3DVALUE u, D3DVALUE v) PURE;
  STDMETHOD(SetVertexColor)(THIS_ DWORD index, D3DCOLOR color) PURE;
  STDMETHOD(SetVertexColorRGB)(THIS_ DWORD index, D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(GetFaces)(THIS_ LPDIRECT3DRMFACEARRAY FAR *array) PURE;
  STDMETHOD(GetGeometry)(THIS_ DWORD FAR *vertex_count, D3DVECTOR FAR *vertices, DWORD FAR *normal_count, D3DVECTOR FAR *normals, DWORD FAR *face_data_size, DWORD FAR *face_data) PURE;
  STDMETHOD(GetTextureCoordinates)(THIS_ DWORD index, D3DVALUE FAR *u, D3DVALUE FAR *v) PURE;
  STDMETHOD_(int, AddVertex)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD_(int, AddNormal)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE2 FAR *face) PURE;
  STDMETHOD_(D3DRMRENDERQUALITY, GetQuality)(THIS) PURE;
  STDMETHOD_(BOOL, GetPerspective)(THIS) PURE;
  STDMETHOD_(int, GetFaceCount)(THIS) PURE;
  STDMETHOD_(int, GetVertexCount)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetVertexColor)(THIS_ DWORD index) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(GetFace)(THIS_ DWORD index, LPDIRECT3DRMFACE2 FAR *face) PURE;
  STDMETHOD(GetVertex)(THIS_ DWORD index, LPD3DVECTOR vector) PURE;
  STDMETHOD(GetNormal)(THIS_ DWORD index, LPD3DVECTOR vector) PURE;
  STDMETHOD(DeleteVertices)(THIS_ DWORD first, DWORD count) PURE;
  STDMETHOD(DeleteNormals)(THIS_ DWORD first, DWORD count) PURE;
  STDMETHOD(DeleteFace)(THIS_ LPDIRECT3DRMFACE2 face) PURE;
  STDMETHOD(Empty)(THIS_ DWORD flags) PURE;
  STDMETHOD(Optimize)(THIS_ DWORD flags) PURE;
  STDMETHOD(AddFacesIndexed)(THIS_ DWORD flags, DWORD FAR *data, DWORD FAR *start, DWORD FAR *count) PURE;
  STDMETHOD(CreateSubMesh)(THIS_ LPUNKNOWN FAR *mesh) PURE;
  STDMETHOD(GetParentMesh)(THIS_ DWORD flags, LPUNKNOWN FAR *parent) PURE;
  STDMETHOD(GetSubMeshes)(THIS_ LPDWORD count, LPUNKNOWN FAR *meshes) PURE;
  STDMETHOD(DeleteSubMesh)(THIS_ LPUNKNOWN mesh) PURE;
  STDMETHOD(Enable)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetEnable)(THIS_ DWORD FAR *flags) PURE;
  STDMETHOD(AddTriangles)(THIS_ DWORD flags, DWORD format, DWORD vertex_count, LPVOID data) PURE;
  STDMETHOD(SetVertices)(THIS_ DWORD start, DWORD count, LPD3DVECTOR vector) PURE;
  STDMETHOD(GetVertices)(THIS_ DWORD start, DWORD FAR *count, LPD3DVECTOR vector) PURE;
  STDMETHOD(SetNormals)(THIS_ DWORD start, DWORD count, LPD3DVECTOR vector) PURE;
  STDMETHOD(GetNormals)(THIS_ DWORD start, DWORD FAR *count, LPD3DVECTOR vector) PURE;
  STDMETHOD_(int, GetNormalCount)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMeshBuilder3_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMeshBuilder3_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMeshBuilder3_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMeshBuilder3_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder3_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMeshBuilder3_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMeshBuilder3_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMeshBuilder3_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMeshBuilder3_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMeshBuilder3_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMeshBuilder3_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMMeshBuilder3_Save(p, a0, a1, a2) (p)->lpVtbl->Save(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_Scale(p, a0, a1, a2) (p)->lpVtbl->Scale(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_Translate(p, a0, a1, a2) (p)->lpVtbl->Translate(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_SetColorSource(p, a0) (p)->lpVtbl->SetColorSource(p, a0)
#define IDirect3DRMMeshBuilder3_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMMeshBuilder3_GenerateNormals(p, a0, a1) (p)->lpVtbl->GenerateNormals(p, a0, a1)
#define IDirect3DRMMeshBuilder3_GetColorSource(p) (p)->lpVtbl->GetColorSource(p)
#define IDirect3DRMMeshBuilder3_AddMesh(p, a0) (p)->lpVtbl->AddMesh(p, a0)
#define IDirect3DRMMeshBuilder3_AddMeshBuilder(p, a0, a1) (p)->lpVtbl->AddMeshBuilder(p, a0, a1)
#define IDirect3DRMMeshBuilder3_AddFrame(p, a0) (p)->lpVtbl->AddFrame(p, a0)
#define IDirect3DRMMeshBuilder3_AddFace(p, a0) (p)->lpVtbl->AddFace(p, a0)
#define IDirect3DRMMeshBuilder3_AddFaces(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->AddFaces(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder3_ReserveSpace(p, a0, a1, a2) (p)->lpVtbl->ReserveSpace(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMMeshBuilder3_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMMeshBuilder3_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMMeshBuilder3_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMMeshBuilder3_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMMeshBuilder3_SetPerspective(p, a0) (p)->lpVtbl->SetPerspective(p, a0)
#define IDirect3DRMMeshBuilder3_SetVertex(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertex(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder3_SetNormal(p, a0, a1, a2, a3) (p)->lpVtbl->SetNormal(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder3_SetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->SetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_SetVertexColor(p, a0, a1) (p)->lpVtbl->SetVertexColor(p, a0, a1)
#define IDirect3DRMMeshBuilder3_SetVertexColorRGB(p, a0, a1, a2, a3) (p)->lpVtbl->SetVertexColorRGB(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder3_GetFaces(p, a0) (p)->lpVtbl->GetFaces(p, a0)
#define IDirect3DRMMeshBuilder3_GetGeometry(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->GetGeometry(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMMeshBuilder3_GetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->GetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_AddVertex(p, a0, a1, a2) (p)->lpVtbl->AddVertex(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_AddNormal(p, a0, a1, a2) (p)->lpVtbl->AddNormal(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRMMeshBuilder3_GetQuality(p) (p)->lpVtbl->GetQuality(p)
#define IDirect3DRMMeshBuilder3_GetPerspective(p) (p)->lpVtbl->GetPerspective(p)
#define IDirect3DRMMeshBuilder3_GetFaceCount(p) (p)->lpVtbl->GetFaceCount(p)
#define IDirect3DRMMeshBuilder3_GetVertexCount(p) (p)->lpVtbl->GetVertexCount(p)
#define IDirect3DRMMeshBuilder3_GetVertexColor(p, a0) (p)->lpVtbl->GetVertexColor(p, a0)
#define IDirect3DRMMeshBuilder3_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRMMeshBuilder3_GetFace(p, a0, a1) (p)->lpVtbl->GetFace(p, a0, a1)
#define IDirect3DRMMeshBuilder3_GetVertex(p, a0, a1) (p)->lpVtbl->GetVertex(p, a0, a1)
#define IDirect3DRMMeshBuilder3_GetNormal(p, a0, a1) (p)->lpVtbl->GetNormal(p, a0, a1)
#define IDirect3DRMMeshBuilder3_DeleteVertices(p, a0, a1) (p)->lpVtbl->DeleteVertices(p, a0, a1)
#define IDirect3DRMMeshBuilder3_DeleteNormals(p, a0, a1) (p)->lpVtbl->DeleteNormals(p, a0, a1)
#define IDirect3DRMMeshBuilder3_DeleteFace(p, a0) (p)->lpVtbl->DeleteFace(p, a0)
#define IDirect3DRMMeshBuilder3_Empty(p, a0) (p)->lpVtbl->Empty(p, a0)
#define IDirect3DRMMeshBuilder3_Optimize(p, a0) (p)->lpVtbl->Optimize(p, a0)
#define IDirect3DRMMeshBuilder3_AddFacesIndexed(p, a0, a1, a2, a3) (p)->lpVtbl->AddFacesIndexed(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder3_CreateSubMesh(p, a0) (p)->lpVtbl->CreateSubMesh(p, a0)
#define IDirect3DRMMeshBuilder3_GetParentMesh(p, a0, a1) (p)->lpVtbl->GetParentMesh(p, a0, a1)
#define IDirect3DRMMeshBuilder3_GetSubMeshes(p, a0, a1) (p)->lpVtbl->GetSubMeshes(p, a0, a1)
#define IDirect3DRMMeshBuilder3_DeleteSubMesh(p, a0) (p)->lpVtbl->DeleteSubMesh(p, a0)
#define IDirect3DRMMeshBuilder3_Enable(p, a0) (p)->lpVtbl->Enable(p, a0)
#define IDirect3DRMMeshBuilder3_GetEnable(p, a0) (p)->lpVtbl->GetEnable(p, a0)
#define IDirect3DRMMeshBuilder3_AddTriangles(p, a0, a1, a2, a3) (p)->lpVtbl->AddTriangles(p, a0, a1, a2, a3)
#define IDirect3DRMMeshBuilder3_SetVertices(p, a0, a1, a2) (p)->lpVtbl->SetVertices(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_GetVertices(p, a0, a1, a2) (p)->lpVtbl->GetVertices(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_SetNormals(p, a0, a1, a2) (p)->lpVtbl->SetNormals(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_GetNormals(p, a0, a1, a2) (p)->lpVtbl->GetNormals(p, a0, a1, a2)
#define IDirect3DRMMeshBuilder3_GetNormalCount(p) (p)->lpVtbl->GetNormalCount(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFace
DECLARE_INTERFACE_(IDirect3DRMFace, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddVertex)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddVertexAndNormalIndexed)(THIS_ DWORD vertex, DWORD normal) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE texture) PURE;
  STDMETHOD(SetTextureCoordinates)(THIS_ DWORD vertex, D3DVALUE u, D3DVALUE v) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL material) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(GetVertex)(THIS_ DWORD index, LPD3DVECTOR vertex, LPD3DVECTOR normal) PURE;
  STDMETHOD(GetVertices)(THIS_ DWORD FAR *vertex_count, LPD3DVECTOR coords, LPD3DVECTOR normals) PURE;
  STDMETHOD(GetTextureCoordinates)(THIS_ DWORD vertex, D3DVALUE FAR *u, D3DVALUE FAR *v) PURE;
  STDMETHOD(GetTextureTopology)(THIS_ BOOL FAR *wrap_u, BOOL FAR *wrap_v) PURE;
  STDMETHOD(GetNormal)(THIS_ LPD3DVECTOR normal) PURE;
  STDMETHOD(GetTexture)(THIS_ LPDIRECT3DRMTEXTURE FAR *texture) PURE;
  STDMETHOD(GetMaterial)(THIS_ LPDIRECT3DRMMATERIAL FAR *material) PURE;
  STDMETHOD_(int, GetVertexCount)(THIS) PURE;
  STDMETHOD_(int, GetVertexIndex)(THIS_ DWORD which) PURE;
  STDMETHOD_(int, GetTextureCoordinateIndex)(THIS_ DWORD which) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFace_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFace_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFace_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFace_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMFace_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMFace_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMFace_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMFace_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMFace_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMFace_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMFace_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMFace_AddVertex(p, a0, a1, a2) (p)->lpVtbl->AddVertex(p, a0, a1, a2)
#define IDirect3DRMFace_AddVertexAndNormalIndexed(p, a0, a1) (p)->lpVtbl->AddVertexAndNormalIndexed(p, a0, a1)
#define IDirect3DRMFace_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMFace_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMFace_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMFace_SetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->SetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMFace_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMFace_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMFace_GetVertex(p, a0, a1, a2) (p)->lpVtbl->GetVertex(p, a0, a1, a2)
#define IDirect3DRMFace_GetVertices(p, a0, a1, a2) (p)->lpVtbl->GetVertices(p, a0, a1, a2)
#define IDirect3DRMFace_GetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->GetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMFace_GetTextureTopology(p, a0, a1) (p)->lpVtbl->GetTextureTopology(p, a0, a1)
#define IDirect3DRMFace_GetNormal(p, a0) (p)->lpVtbl->GetNormal(p, a0)
#define IDirect3DRMFace_GetTexture(p, a0) (p)->lpVtbl->GetTexture(p, a0)
#define IDirect3DRMFace_GetMaterial(p, a0) (p)->lpVtbl->GetMaterial(p, a0)
#define IDirect3DRMFace_GetVertexCount(p) (p)->lpVtbl->GetVertexCount(p)
#define IDirect3DRMFace_GetVertexIndex(p, a0) (p)->lpVtbl->GetVertexIndex(p, a0)
#define IDirect3DRMFace_GetTextureCoordinateIndex(p, a0) (p)->lpVtbl->GetTextureCoordinateIndex(p, a0)
#define IDirect3DRMFace_GetColor(p) (p)->lpVtbl->GetColor(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFace2
DECLARE_INTERFACE_(IDirect3DRMFace2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddVertex)(THIS_ D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddVertexAndNormalIndexed)(THIS_ DWORD vertex, DWORD normal) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetTexture)(THIS_ LPDIRECT3DRMTEXTURE3 texture) PURE;
  STDMETHOD(SetTextureCoordinates)(THIS_ DWORD vertex, D3DVALUE u, D3DVALUE v) PURE;
  STDMETHOD(SetMaterial)(THIS_ LPDIRECT3DRMMATERIAL2 material) PURE;
  STDMETHOD(SetTextureTopology)(THIS_ BOOL wrap_u, BOOL wrap_v) PURE;
  STDMETHOD(GetVertex)(THIS_ DWORD index, LPD3DVECTOR vertex, LPD3DVECTOR normal) PURE;
  STDMETHOD(GetVertices)(THIS_ DWORD FAR *vertex_count, LPD3DVECTOR coords, LPD3DVECTOR normals) PURE;
  STDMETHOD(GetTextureCoordinates)(THIS_ DWORD vertex, D3DVALUE FAR *u, D3DVALUE FAR *v) PURE;
  STDMETHOD(GetTextureTopology)(THIS_ BOOL FAR *wrap_u, BOOL FAR *wrap_v) PURE;
  STDMETHOD(GetNormal)(THIS_ LPD3DVECTOR normal) PURE;
  STDMETHOD(GetTexture)(THIS_ LPDIRECT3DRMTEXTURE3 FAR *texture) PURE;
  STDMETHOD(GetMaterial)(THIS_ LPDIRECT3DRMMATERIAL2 FAR *material) PURE;
  STDMETHOD_(int, GetVertexCount)(THIS) PURE;
  STDMETHOD_(int, GetVertexIndex)(THIS_ DWORD which) PURE;
  STDMETHOD_(int, GetTextureCoordinateIndex)(THIS_ DWORD which) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFace2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFace2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFace2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFace2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMFace2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMFace2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMFace2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMFace2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMFace2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMFace2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMFace2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMFace2_AddVertex(p, a0, a1, a2) (p)->lpVtbl->AddVertex(p, a0, a1, a2)
#define IDirect3DRMFace2_AddVertexAndNormalIndexed(p, a0, a1) (p)->lpVtbl->AddVertexAndNormalIndexed(p, a0, a1)
#define IDirect3DRMFace2_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMFace2_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMFace2_SetTexture(p, a0) (p)->lpVtbl->SetTexture(p, a0)
#define IDirect3DRMFace2_SetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->SetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMFace2_SetMaterial(p, a0) (p)->lpVtbl->SetMaterial(p, a0)
#define IDirect3DRMFace2_SetTextureTopology(p, a0, a1) (p)->lpVtbl->SetTextureTopology(p, a0, a1)
#define IDirect3DRMFace2_GetVertex(p, a0, a1, a2) (p)->lpVtbl->GetVertex(p, a0, a1, a2)
#define IDirect3DRMFace2_GetVertices(p, a0, a1, a2) (p)->lpVtbl->GetVertices(p, a0, a1, a2)
#define IDirect3DRMFace2_GetTextureCoordinates(p, a0, a1, a2) (p)->lpVtbl->GetTextureCoordinates(p, a0, a1, a2)
#define IDirect3DRMFace2_GetTextureTopology(p, a0, a1) (p)->lpVtbl->GetTextureTopology(p, a0, a1)
#define IDirect3DRMFace2_GetNormal(p, a0) (p)->lpVtbl->GetNormal(p, a0)
#define IDirect3DRMFace2_GetTexture(p, a0) (p)->lpVtbl->GetTexture(p, a0)
#define IDirect3DRMFace2_GetMaterial(p, a0) (p)->lpVtbl->GetMaterial(p, a0)
#define IDirect3DRMFace2_GetVertexCount(p) (p)->lpVtbl->GetVertexCount(p)
#define IDirect3DRMFace2_GetVertexIndex(p, a0) (p)->lpVtbl->GetVertexIndex(p, a0)
#define IDirect3DRMFace2_GetTextureCoordinateIndex(p, a0) (p)->lpVtbl->GetTextureCoordinateIndex(p, a0)
#define IDirect3DRMFace2_GetColor(p) (p)->lpVtbl->GetColor(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMLight
DECLARE_INTERFACE_(IDirect3DRMLight, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(SetType)(THIS_ D3DRMLIGHTTYPE type) PURE;
  STDMETHOD(SetColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(SetColorRGB)(THIS_ D3DVALUE red, D3DVALUE green, D3DVALUE blue) PURE;
  STDMETHOD(SetRange)(THIS_ D3DVALUE range) PURE;
  STDMETHOD(SetUmbra)(THIS_ D3DVALUE umbra) PURE;
  STDMETHOD(SetPenumbra)(THIS_ D3DVALUE penumbra) PURE;
  STDMETHOD(SetConstantAttenuation)(THIS_ D3DVALUE value) PURE;
  STDMETHOD(SetLinearAttenuation)(THIS_ D3DVALUE value) PURE;
  STDMETHOD(SetQuadraticAttenuation)(THIS_ D3DVALUE value) PURE;
  STDMETHOD_(D3DVALUE, GetRange)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetUmbra)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetPenumbra)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetConstantAttenuation)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetLinearAttenuation)(THIS) PURE;
  STDMETHOD_(D3DVALUE, GetQuadraticAttenuation)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetColor)(THIS) PURE;
  STDMETHOD_(D3DRMLIGHTTYPE, GetType)(THIS) PURE;
  STDMETHOD(SetEnableFrame)(THIS_ LPDIRECT3DRMFRAME frame) PURE;
  STDMETHOD(GetEnableFrame)(THIS_ LPDIRECT3DRMFRAME FAR *frame) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMLight_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMLight_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMLight_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMLight_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMLight_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMLight_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMLight_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMLight_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMLight_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMLight_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMLight_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMLight_SetType(p, a0) (p)->lpVtbl->SetType(p, a0)
#define IDirect3DRMLight_SetColor(p, a0) (p)->lpVtbl->SetColor(p, a0)
#define IDirect3DRMLight_SetColorRGB(p, a0, a1, a2) (p)->lpVtbl->SetColorRGB(p, a0, a1, a2)
#define IDirect3DRMLight_SetRange(p, a0) (p)->lpVtbl->SetRange(p, a0)
#define IDirect3DRMLight_SetUmbra(p, a0) (p)->lpVtbl->SetUmbra(p, a0)
#define IDirect3DRMLight_SetPenumbra(p, a0) (p)->lpVtbl->SetPenumbra(p, a0)
#define IDirect3DRMLight_SetConstantAttenuation(p, a0) (p)->lpVtbl->SetConstantAttenuation(p, a0)
#define IDirect3DRMLight_SetLinearAttenuation(p, a0) (p)->lpVtbl->SetLinearAttenuation(p, a0)
#define IDirect3DRMLight_SetQuadraticAttenuation(p, a0) (p)->lpVtbl->SetQuadraticAttenuation(p, a0)
#define IDirect3DRMLight_GetRange(p) (p)->lpVtbl->GetRange(p)
#define IDirect3DRMLight_GetUmbra(p) (p)->lpVtbl->GetUmbra(p)
#define IDirect3DRMLight_GetPenumbra(p) (p)->lpVtbl->GetPenumbra(p)
#define IDirect3DRMLight_GetConstantAttenuation(p) (p)->lpVtbl->GetConstantAttenuation(p)
#define IDirect3DRMLight_GetLinearAttenuation(p) (p)->lpVtbl->GetLinearAttenuation(p)
#define IDirect3DRMLight_GetQuadraticAttenuation(p) (p)->lpVtbl->GetQuadraticAttenuation(p)
#define IDirect3DRMLight_GetColor(p) (p)->lpVtbl->GetColor(p)
#define IDirect3DRMLight_GetType(p) (p)->lpVtbl->GetType(p)
#define IDirect3DRMLight_SetEnableFrame(p, a0) (p)->lpVtbl->SetEnableFrame(p, a0)
#define IDirect3DRMLight_GetEnableFrame(p, a0) (p)->lpVtbl->GetEnableFrame(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMTexture
DECLARE_INTERFACE_(IDirect3DRMTexture, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(InitFromFile)(THIS_ const char FAR *filename) PURE;
  STDMETHOD(InitFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(InitFromResource)(THIS_ HRSRC resource) PURE;
  STDMETHOD(Changed)(THIS_ BOOL pixels, BOOL palette) PURE;
  STDMETHOD(SetColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetDecalSize)(THIS_ D3DVALUE width, D3DVALUE height) PURE;
  STDMETHOD(SetDecalOrigin)(THIS_ LONG x, LONG y) PURE;
  STDMETHOD(SetDecalScale)(THIS_ DWORD scale) PURE;
  STDMETHOD(SetDecalTransparency)(THIS_ BOOL transparency) PURE;
  STDMETHOD(SetDecalTransparentColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(GetDecalSize)(THIS_ D3DVALUE FAR *width, D3DVALUE FAR *height) PURE;
  STDMETHOD(GetDecalOrigin)(THIS_ LONG FAR *x, LONG FAR *y) PURE;
  STDMETHOD_(D3DRMIMAGE FAR *, GetImage)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetColors)(THIS) PURE;
  STDMETHOD_(DWORD, GetDecalScale)(THIS) PURE;
  STDMETHOD_(BOOL, GetDecalTransparency)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetDecalTransparentColor)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMTexture_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMTexture_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMTexture_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMTexture_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMTexture_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMTexture_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMTexture_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMTexture_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMTexture_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMTexture_InitFromFile(p, a0) (p)->lpVtbl->InitFromFile(p, a0)
#define IDirect3DRMTexture_InitFromSurface(p, a0) (p)->lpVtbl->InitFromSurface(p, a0)
#define IDirect3DRMTexture_InitFromResource(p, a0) (p)->lpVtbl->InitFromResource(p, a0)
#define IDirect3DRMTexture_Changed(p, a0, a1) (p)->lpVtbl->Changed(p, a0, a1)
#define IDirect3DRMTexture_SetColors(p, a0) (p)->lpVtbl->SetColors(p, a0)
#define IDirect3DRMTexture_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMTexture_SetDecalSize(p, a0, a1) (p)->lpVtbl->SetDecalSize(p, a0, a1)
#define IDirect3DRMTexture_SetDecalOrigin(p, a0, a1) (p)->lpVtbl->SetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture_SetDecalScale(p, a0) (p)->lpVtbl->SetDecalScale(p, a0)
#define IDirect3DRMTexture_SetDecalTransparency(p, a0) (p)->lpVtbl->SetDecalTransparency(p, a0)
#define IDirect3DRMTexture_SetDecalTransparentColor(p, a0) (p)->lpVtbl->SetDecalTransparentColor(p, a0)
#define IDirect3DRMTexture_GetDecalSize(p, a0, a1) (p)->lpVtbl->GetDecalSize(p, a0, a1)
#define IDirect3DRMTexture_GetDecalOrigin(p, a0, a1) (p)->lpVtbl->GetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture_GetImage(p) (p)->lpVtbl->GetImage(p)
#define IDirect3DRMTexture_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMTexture_GetColors(p) (p)->lpVtbl->GetColors(p)
#define IDirect3DRMTexture_GetDecalScale(p) (p)->lpVtbl->GetDecalScale(p)
#define IDirect3DRMTexture_GetDecalTransparency(p) (p)->lpVtbl->GetDecalTransparency(p)
#define IDirect3DRMTexture_GetDecalTransparentColor(p) (p)->lpVtbl->GetDecalTransparentColor(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMTexture2
DECLARE_INTERFACE_(IDirect3DRMTexture2, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(InitFromFile)(THIS_ const char FAR *filename) PURE;
  STDMETHOD(InitFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(InitFromResource)(THIS_ HRSRC resource) PURE;
  STDMETHOD(Changed)(THIS_ BOOL pixels, BOOL palette) PURE;
  STDMETHOD(SetColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetDecalSize)(THIS_ D3DVALUE width, D3DVALUE height) PURE;
  STDMETHOD(SetDecalOrigin)(THIS_ LONG x, LONG y) PURE;
  STDMETHOD(SetDecalScale)(THIS_ DWORD scale) PURE;
  STDMETHOD(SetDecalTransparency)(THIS_ BOOL transparency) PURE;
  STDMETHOD(SetDecalTransparentColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(GetDecalSize)(THIS_ D3DVALUE FAR *width, D3DVALUE FAR *height) PURE;
  STDMETHOD(GetDecalOrigin)(THIS_ LONG FAR *x, LONG FAR *y) PURE;
  STDMETHOD_(D3DRMIMAGE FAR *, GetImage)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetColors)(THIS) PURE;
  STDMETHOD_(DWORD, GetDecalScale)(THIS) PURE;
  STDMETHOD_(BOOL, GetDecalTransparency)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetDecalTransparentColor)(THIS) PURE;
  STDMETHOD(InitFromImage)(THIS_ LPD3DRMIMAGE image) PURE;
  STDMETHOD(InitFromResource2)(THIS_ HMODULE module, LPCSTR name, LPCSTR type) PURE;
  STDMETHOD(GenerateMIPMap)(THIS_ DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMTexture2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMTexture2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMTexture2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMTexture2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMTexture2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMTexture2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMTexture2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMTexture2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMTexture2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMTexture2_InitFromFile(p, a0) (p)->lpVtbl->InitFromFile(p, a0)
#define IDirect3DRMTexture2_InitFromSurface(p, a0) (p)->lpVtbl->InitFromSurface(p, a0)
#define IDirect3DRMTexture2_InitFromResource(p, a0) (p)->lpVtbl->InitFromResource(p, a0)
#define IDirect3DRMTexture2_Changed(p, a0, a1) (p)->lpVtbl->Changed(p, a0, a1)
#define IDirect3DRMTexture2_SetColors(p, a0) (p)->lpVtbl->SetColors(p, a0)
#define IDirect3DRMTexture2_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMTexture2_SetDecalSize(p, a0, a1) (p)->lpVtbl->SetDecalSize(p, a0, a1)
#define IDirect3DRMTexture2_SetDecalOrigin(p, a0, a1) (p)->lpVtbl->SetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture2_SetDecalScale(p, a0) (p)->lpVtbl->SetDecalScale(p, a0)
#define IDirect3DRMTexture2_SetDecalTransparency(p, a0) (p)->lpVtbl->SetDecalTransparency(p, a0)
#define IDirect3DRMTexture2_SetDecalTransparentColor(p, a0) (p)->lpVtbl->SetDecalTransparentColor(p, a0)
#define IDirect3DRMTexture2_GetDecalSize(p, a0, a1) (p)->lpVtbl->GetDecalSize(p, a0, a1)
#define IDirect3DRMTexture2_GetDecalOrigin(p, a0, a1) (p)->lpVtbl->GetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture2_GetImage(p) (p)->lpVtbl->GetImage(p)
#define IDirect3DRMTexture2_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMTexture2_GetColors(p) (p)->lpVtbl->GetColors(p)
#define IDirect3DRMTexture2_GetDecalScale(p) (p)->lpVtbl->GetDecalScale(p)
#define IDirect3DRMTexture2_GetDecalTransparency(p) (p)->lpVtbl->GetDecalTransparency(p)
#define IDirect3DRMTexture2_GetDecalTransparentColor(p) (p)->lpVtbl->GetDecalTransparentColor(p)
#define IDirect3DRMTexture2_InitFromImage(p, a0) (p)->lpVtbl->InitFromImage(p, a0)
#define IDirect3DRMTexture2_InitFromResource2(p, a0, a1, a2) (p)->lpVtbl->InitFromResource2(p, a0, a1, a2)
#define IDirect3DRMTexture2_GenerateMIPMap(p, a0) (p)->lpVtbl->GenerateMIPMap(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMTexture3
DECLARE_INTERFACE_(IDirect3DRMTexture3, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(InitFromFile)(THIS_ const char FAR *filename) PURE;
  STDMETHOD(InitFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface) PURE;
  STDMETHOD(InitFromResource)(THIS_ HRSRC resource) PURE;
  STDMETHOD(Changed)(THIS_ DWORD flags, DWORD count, LPRECT rects) PURE;
  STDMETHOD(SetColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(SetDecalSize)(THIS_ D3DVALUE width, D3DVALUE height) PURE;
  STDMETHOD(SetDecalOrigin)(THIS_ LONG x, LONG y) PURE;
  STDMETHOD(SetDecalScale)(THIS_ DWORD scale) PURE;
  STDMETHOD(SetDecalTransparency)(THIS_ BOOL transparency) PURE;
  STDMETHOD(SetDecalTransparentColor)(THIS_ D3DCOLOR color) PURE;
  STDMETHOD(GetDecalSize)(THIS_ D3DVALUE FAR *width, D3DVALUE FAR *height) PURE;
  STDMETHOD(GetDecalOrigin)(THIS_ LONG FAR *x, LONG FAR *y) PURE;
  STDMETHOD_(D3DRMIMAGE FAR *, GetImage)(THIS) PURE;
  STDMETHOD_(DWORD, GetShades)(THIS) PURE;
  STDMETHOD_(DWORD, GetColors)(THIS) PURE;
  STDMETHOD_(DWORD, GetDecalScale)(THIS) PURE;
  STDMETHOD_(BOOL, GetDecalTransparency)(THIS) PURE;
  STDMETHOD_(D3DCOLOR, GetDecalTransparentColor)(THIS) PURE;
  STDMETHOD(InitFromImage)(THIS_ LPD3DRMIMAGE image) PURE;
  STDMETHOD(InitFromResource2)(THIS_ HMODULE module, LPCSTR name, LPCSTR type) PURE;
  STDMETHOD(GenerateMIPMap)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetSurface)(THIS_ DWORD flags, LPDIRECTDRAWSURFACE FAR *surface) PURE;
  STDMETHOD(SetCacheOptions)(THIS_ LONG importance, DWORD flags) PURE;
  STDMETHOD(GetCacheOptions)(THIS_ LPLONG importance, LPDWORD flags) PURE;
  STDMETHOD(SetDownsampleCallback)(THIS_ D3DRMDOWNSAMPLECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetValidationCallback)(THIS_ D3DRMVALIDATIONCALLBACK cb, LPVOID arg) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMTexture3_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMTexture3_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMTexture3_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMTexture3_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMTexture3_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture3_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMTexture3_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMTexture3_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMTexture3_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMTexture3_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMTexture3_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMTexture3_InitFromFile(p, a0) (p)->lpVtbl->InitFromFile(p, a0)
#define IDirect3DRMTexture3_InitFromSurface(p, a0) (p)->lpVtbl->InitFromSurface(p, a0)
#define IDirect3DRMTexture3_InitFromResource(p, a0) (p)->lpVtbl->InitFromResource(p, a0)
#define IDirect3DRMTexture3_Changed(p, a0, a1, a2) (p)->lpVtbl->Changed(p, a0, a1, a2)
#define IDirect3DRMTexture3_SetColors(p, a0) (p)->lpVtbl->SetColors(p, a0)
#define IDirect3DRMTexture3_SetShades(p, a0) (p)->lpVtbl->SetShades(p, a0)
#define IDirect3DRMTexture3_SetDecalSize(p, a0, a1) (p)->lpVtbl->SetDecalSize(p, a0, a1)
#define IDirect3DRMTexture3_SetDecalOrigin(p, a0, a1) (p)->lpVtbl->SetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture3_SetDecalScale(p, a0) (p)->lpVtbl->SetDecalScale(p, a0)
#define IDirect3DRMTexture3_SetDecalTransparency(p, a0) (p)->lpVtbl->SetDecalTransparency(p, a0)
#define IDirect3DRMTexture3_SetDecalTransparentColor(p, a0) (p)->lpVtbl->SetDecalTransparentColor(p, a0)
#define IDirect3DRMTexture3_GetDecalSize(p, a0, a1) (p)->lpVtbl->GetDecalSize(p, a0, a1)
#define IDirect3DRMTexture3_GetDecalOrigin(p, a0, a1) (p)->lpVtbl->GetDecalOrigin(p, a0, a1)
#define IDirect3DRMTexture3_GetImage(p) (p)->lpVtbl->GetImage(p)
#define IDirect3DRMTexture3_GetShades(p) (p)->lpVtbl->GetShades(p)
#define IDirect3DRMTexture3_GetColors(p) (p)->lpVtbl->GetColors(p)
#define IDirect3DRMTexture3_GetDecalScale(p) (p)->lpVtbl->GetDecalScale(p)
#define IDirect3DRMTexture3_GetDecalTransparency(p) (p)->lpVtbl->GetDecalTransparency(p)
#define IDirect3DRMTexture3_GetDecalTransparentColor(p) (p)->lpVtbl->GetDecalTransparentColor(p)
#define IDirect3DRMTexture3_InitFromImage(p, a0) (p)->lpVtbl->InitFromImage(p, a0)
#define IDirect3DRMTexture3_InitFromResource2(p, a0, a1, a2) (p)->lpVtbl->InitFromResource2(p, a0, a1, a2)
#define IDirect3DRMTexture3_GenerateMIPMap(p, a0) (p)->lpVtbl->GenerateMIPMap(p, a0)
#define IDirect3DRMTexture3_GetSurface(p, a0, a1) (p)->lpVtbl->GetSurface(p, a0, a1)
#define IDirect3DRMTexture3_SetCacheOptions(p, a0, a1) (p)->lpVtbl->SetCacheOptions(p, a0, a1)
#define IDirect3DRMTexture3_GetCacheOptions(p, a0, a1) (p)->lpVtbl->GetCacheOptions(p, a0, a1)
#define IDirect3DRMTexture3_SetDownsampleCallback(p, a0, a1) (p)->lpVtbl->SetDownsampleCallback(p, a0, a1)
#define IDirect3DRMTexture3_SetValidationCallback(p, a0, a1) (p)->lpVtbl->SetValidationCallback(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMWrap
DECLARE_INTERFACE_(IDirect3DRMWrap, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ D3DRMWRAPTYPE type, LPDIRECT3DRMFRAME reference, D3DVALUE ox, D3DVALUE oy, D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv) PURE;
  STDMETHOD(Apply)(THIS_ LPDIRECT3DRMOBJECT object) PURE;
  STDMETHOD(ApplyRelative)(THIS_ LPDIRECT3DRMFRAME frame, LPDIRECT3DRMOBJECT object) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMWrap_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMWrap_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMWrap_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMWrap_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMWrap_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMWrap_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMWrap_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMWrap_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMWrap_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMWrap_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMWrap_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMWrap_Init(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14) (p)->lpVtbl->Init(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14)
#define IDirect3DRMWrap_Apply(p, a0) (p)->lpVtbl->Apply(p, a0)
#define IDirect3DRMWrap_ApplyRelative(p, a0, a1) (p)->lpVtbl->ApplyRelative(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMaterial
DECLARE_INTERFACE_(IDirect3DRMMaterial, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(SetPower)(THIS_ D3DVALUE power) PURE;
  STDMETHOD(SetSpecular)(THIS_ D3DVALUE r, D3DVALUE g, D3DVALUE b) PURE;
  STDMETHOD(SetEmissive)(THIS_ D3DVALUE r, D3DVALUE g, D3DVALUE b) PURE;
  STDMETHOD_(D3DVALUE, GetPower)(THIS) PURE;
  STDMETHOD(GetSpecular)(THIS_ D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) PURE;
  STDMETHOD(GetEmissive)(THIS_ D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMaterial_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMaterial_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMaterial_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMaterial_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMaterial_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMaterial_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMaterial_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMaterial_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMaterial_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMaterial_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMaterial_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMaterial_SetPower(p, a0) (p)->lpVtbl->SetPower(p, a0)
#define IDirect3DRMMaterial_SetSpecular(p, a0, a1, a2) (p)->lpVtbl->SetSpecular(p, a0, a1, a2)
#define IDirect3DRMMaterial_SetEmissive(p, a0, a1, a2) (p)->lpVtbl->SetEmissive(p, a0, a1, a2)
#define IDirect3DRMMaterial_GetPower(p) (p)->lpVtbl->GetPower(p)
#define IDirect3DRMMaterial_GetSpecular(p, a0, a1, a2) (p)->lpVtbl->GetSpecular(p, a0, a1, a2)
#define IDirect3DRMMaterial_GetEmissive(p, a0, a1, a2) (p)->lpVtbl->GetEmissive(p, a0, a1, a2)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMMaterial2
DECLARE_INTERFACE_(IDirect3DRMMaterial2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(SetPower)(THIS_ D3DVALUE power) PURE;
  STDMETHOD(SetSpecular)(THIS_ D3DVALUE r, D3DVALUE g, D3DVALUE b) PURE;
  STDMETHOD(SetEmissive)(THIS_ D3DVALUE r, D3DVALUE g, D3DVALUE b) PURE;
  STDMETHOD_(D3DVALUE, GetPower)(THIS) PURE;
  STDMETHOD(GetSpecular)(THIS_ D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) PURE;
  STDMETHOD(GetEmissive)(THIS_ D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) PURE;
  STDMETHOD(GetAmbient)(THIS_ D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) PURE;
  STDMETHOD(SetAmbient)(THIS_ D3DVALUE r, D3DVALUE g, D3DVALUE b) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMMaterial2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMMaterial2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMMaterial2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMMaterial2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMMaterial2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMMaterial2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMMaterial2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMMaterial2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMMaterial2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMMaterial2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMMaterial2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMMaterial2_SetPower(p, a0) (p)->lpVtbl->SetPower(p, a0)
#define IDirect3DRMMaterial2_SetSpecular(p, a0, a1, a2) (p)->lpVtbl->SetSpecular(p, a0, a1, a2)
#define IDirect3DRMMaterial2_SetEmissive(p, a0, a1, a2) (p)->lpVtbl->SetEmissive(p, a0, a1, a2)
#define IDirect3DRMMaterial2_GetPower(p) (p)->lpVtbl->GetPower(p)
#define IDirect3DRMMaterial2_GetSpecular(p, a0, a1, a2) (p)->lpVtbl->GetSpecular(p, a0, a1, a2)
#define IDirect3DRMMaterial2_GetEmissive(p, a0, a1, a2) (p)->lpVtbl->GetEmissive(p, a0, a1, a2)
#define IDirect3DRMMaterial2_GetAmbient(p, a0, a1, a2) (p)->lpVtbl->GetAmbient(p, a0, a1, a2)
#define IDirect3DRMMaterial2_SetAmbient(p, a0, a1, a2) (p)->lpVtbl->SetAmbient(p, a0, a1, a2)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMAnimation
DECLARE_INTERFACE_(IDirect3DRMAnimation, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(SetOptions)(THIS_ D3DRMANIMATIONOPTIONS flags) PURE;
  STDMETHOD(AddRotateKey)(THIS_ D3DVALUE time, D3DRMQUATERNION FAR *q) PURE;
  STDMETHOD(AddPositionKey)(THIS_ D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddScaleKey)(THIS_ D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(DeleteKey)(THIS_ D3DVALUE time) PURE;
  STDMETHOD(SetFrame)(THIS_ LPDIRECT3DRMFRAME frame) PURE;
  STDMETHOD(SetTime)(THIS_ D3DVALUE time) PURE;
  STDMETHOD_(D3DRMANIMATIONOPTIONS, GetOptions)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMAnimation_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMAnimation_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMAnimation_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMAnimation_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMAnimation_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimation_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimation_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMAnimation_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMAnimation_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMAnimation_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMAnimation_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMAnimation_SetOptions(p, a0) (p)->lpVtbl->SetOptions(p, a0)
#define IDirect3DRMAnimation_AddRotateKey(p, a0, a1) (p)->lpVtbl->AddRotateKey(p, a0, a1)
#define IDirect3DRMAnimation_AddPositionKey(p, a0, a1, a2, a3) (p)->lpVtbl->AddPositionKey(p, a0, a1, a2, a3)
#define IDirect3DRMAnimation_AddScaleKey(p, a0, a1, a2, a3) (p)->lpVtbl->AddScaleKey(p, a0, a1, a2, a3)
#define IDirect3DRMAnimation_DeleteKey(p, a0) (p)->lpVtbl->DeleteKey(p, a0)
#define IDirect3DRMAnimation_SetFrame(p, a0) (p)->lpVtbl->SetFrame(p, a0)
#define IDirect3DRMAnimation_SetTime(p, a0) (p)->lpVtbl->SetTime(p, a0)
#define IDirect3DRMAnimation_GetOptions(p) (p)->lpVtbl->GetOptions(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMAnimation2
DECLARE_INTERFACE_(IDirect3DRMAnimation2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(SetOptions)(THIS_ D3DRMANIMATIONOPTIONS flags) PURE;
  STDMETHOD(AddRotateKey)(THIS_ D3DVALUE time, D3DRMQUATERNION FAR *q) PURE;
  STDMETHOD(AddPositionKey)(THIS_ D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(AddScaleKey)(THIS_ D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) PURE;
  STDMETHOD(DeleteKey)(THIS_ D3DVALUE time) PURE;
  STDMETHOD(SetFrame)(THIS_ LPDIRECT3DRMFRAME3 frame) PURE;
  STDMETHOD(SetTime)(THIS_ D3DVALUE time) PURE;
  STDMETHOD_(D3DRMANIMATIONOPTIONS, GetOptions)(THIS) PURE;
  STDMETHOD(GetFrame)(THIS_ LPDIRECT3DRMFRAME3 FAR *frame) PURE;
  STDMETHOD(DeleteKeyByID)(THIS_ DWORD id) PURE;
  STDMETHOD(AddKey)(THIS_ LPD3DRMANIMATIONKEY key) PURE;
  STDMETHOD(ModifyKey)(THIS_ LPD3DRMANIMATIONKEY key) PURE;
  STDMETHOD(GetKeys)(THIS_ D3DVALUE time1, D3DVALUE time2, DWORD FAR *count, LPD3DRMANIMATIONKEY keys) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMAnimation2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMAnimation2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMAnimation2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMAnimation2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMAnimation2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimation2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimation2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMAnimation2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMAnimation2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMAnimation2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMAnimation2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMAnimation2_SetOptions(p, a0) (p)->lpVtbl->SetOptions(p, a0)
#define IDirect3DRMAnimation2_AddRotateKey(p, a0, a1) (p)->lpVtbl->AddRotateKey(p, a0, a1)
#define IDirect3DRMAnimation2_AddPositionKey(p, a0, a1, a2, a3) (p)->lpVtbl->AddPositionKey(p, a0, a1, a2, a3)
#define IDirect3DRMAnimation2_AddScaleKey(p, a0, a1, a2, a3) (p)->lpVtbl->AddScaleKey(p, a0, a1, a2, a3)
#define IDirect3DRMAnimation2_DeleteKey(p, a0) (p)->lpVtbl->DeleteKey(p, a0)
#define IDirect3DRMAnimation2_SetFrame(p, a0) (p)->lpVtbl->SetFrame(p, a0)
#define IDirect3DRMAnimation2_SetTime(p, a0) (p)->lpVtbl->SetTime(p, a0)
#define IDirect3DRMAnimation2_GetOptions(p) (p)->lpVtbl->GetOptions(p)
#define IDirect3DRMAnimation2_GetFrame(p, a0) (p)->lpVtbl->GetFrame(p, a0)
#define IDirect3DRMAnimation2_DeleteKeyByID(p, a0) (p)->lpVtbl->DeleteKeyByID(p, a0)
#define IDirect3DRMAnimation2_AddKey(p, a0) (p)->lpVtbl->AddKey(p, a0)
#define IDirect3DRMAnimation2_ModifyKey(p, a0) (p)->lpVtbl->ModifyKey(p, a0)
#define IDirect3DRMAnimation2_GetKeys(p, a0, a1, a2, a3) (p)->lpVtbl->GetKeys(p, a0, a1, a2, a3)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMAnimationSet
DECLARE_INTERFACE_(IDirect3DRMAnimationSet, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddAnimation)(THIS_ LPDIRECT3DRMANIMATION animation) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg, LPDIRECT3DRMFRAME parent) PURE;
  STDMETHOD(DeleteAnimation)(THIS_ LPDIRECT3DRMANIMATION animation) PURE;
  STDMETHOD(SetTime)(THIS_ D3DVALUE time) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMAnimationSet_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMAnimationSet_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMAnimationSet_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMAnimationSet_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMAnimationSet_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimationSet_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimationSet_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMAnimationSet_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMAnimationSet_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMAnimationSet_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMAnimationSet_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMAnimationSet_AddAnimation(p, a0) (p)->lpVtbl->AddAnimation(p, a0)
#define IDirect3DRMAnimationSet_Load(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMAnimationSet_DeleteAnimation(p, a0) (p)->lpVtbl->DeleteAnimation(p, a0)
#define IDirect3DRMAnimationSet_SetTime(p, a0) (p)->lpVtbl->SetTime(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMAnimationSet2
DECLARE_INTERFACE_(IDirect3DRMAnimationSet2, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AddAnimation)(THIS_ LPDIRECT3DRMANIMATION2 animation) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg, LPDIRECT3DRMFRAME3 parent) PURE;
  STDMETHOD(DeleteAnimation)(THIS_ LPDIRECT3DRMANIMATION2 animation) PURE;
  STDMETHOD(SetTime)(THIS_ D3DVALUE time) PURE;
  STDMETHOD(GetAnimations)(THIS_ LPDIRECT3DRMANIMATIONARRAY FAR *array) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMAnimationSet2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMAnimationSet2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMAnimationSet2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMAnimationSet2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMAnimationSet2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimationSet2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMAnimationSet2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMAnimationSet2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMAnimationSet2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMAnimationSet2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMAnimationSet2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMAnimationSet2_AddAnimation(p, a0) (p)->lpVtbl->AddAnimation(p, a0)
#define IDirect3DRMAnimationSet2_Load(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMAnimationSet2_DeleteAnimation(p, a0) (p)->lpVtbl->DeleteAnimation(p, a0)
#define IDirect3DRMAnimationSet2_SetTime(p, a0) (p)->lpVtbl->SetTime(p, a0)
#define IDirect3DRMAnimationSet2_GetAnimations(p, a0) (p)->lpVtbl->GetAnimations(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMUserVisual
DECLARE_INTERFACE_(IDirect3DRMUserVisual, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ D3DRMUSERVISUALCALLBACK cb, LPVOID arg) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMUserVisual_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMUserVisual_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMUserVisual_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMUserVisual_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMUserVisual_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMUserVisual_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMUserVisual_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMUserVisual_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMUserVisual_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMUserVisual_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMUserVisual_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMUserVisual_Init(p, a0, a1) (p)->lpVtbl->Init(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMShadow
DECLARE_INTERFACE_(IDirect3DRMShadow, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMShadow_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMShadow_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMShadow_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMShadow_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMShadow_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMShadow_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMShadow_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMShadow_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMShadow_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMShadow_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMShadow_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMShadow_Init(p, a0, a1, a2, a3, a4, a5, a6, a7) (p)->lpVtbl->Init(p, a0, a1, a2, a3, a4, a5, a6, a7)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMShadow2
DECLARE_INTERFACE_(IDirect3DRMShadow2, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ LPUNKNOWN object, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz) PURE;
  STDMETHOD(GetVisual)(THIS_ LPDIRECT3DRMVISUAL FAR *visual) PURE;
  STDMETHOD(SetVisual)(THIS_ LPUNKNOWN visual, DWORD flags) PURE;
  STDMETHOD(GetLight)(THIS_ LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(SetLight)(THIS_ LPDIRECT3DRMLIGHT light, DWORD flags) PURE;
  STDMETHOD(GetPlane)(THIS_ LPD3DVALUE px, LPD3DVALUE py, LPD3DVALUE pz, LPD3DVALUE nx, LPD3DVALUE ny, LPD3DVALUE nz) PURE;
  STDMETHOD(SetPlane)(THIS_ D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, DWORD flags) PURE;
  STDMETHOD(GetOptions)(THIS_ LPDWORD flags) PURE;
  STDMETHOD(SetOptions)(THIS_ DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMShadow2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMShadow2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMShadow2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMShadow2_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMShadow2_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMShadow2_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMShadow2_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMShadow2_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMShadow2_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMShadow2_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMShadow2_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMShadow2_Init(p, a0, a1, a2, a3, a4, a5, a6, a7) (p)->lpVtbl->Init(p, a0, a1, a2, a3, a4, a5, a6, a7)
#define IDirect3DRMShadow2_GetVisual(p, a0) (p)->lpVtbl->GetVisual(p, a0)
#define IDirect3DRMShadow2_SetVisual(p, a0, a1) (p)->lpVtbl->SetVisual(p, a0, a1)
#define IDirect3DRMShadow2_GetLight(p, a0) (p)->lpVtbl->GetLight(p, a0)
#define IDirect3DRMShadow2_SetLight(p, a0, a1) (p)->lpVtbl->SetLight(p, a0, a1)
#define IDirect3DRMShadow2_GetPlane(p, a0, a1, a2, a3, a4, a5) (p)->lpVtbl->GetPlane(p, a0, a1, a2, a3, a4, a5)
#define IDirect3DRMShadow2_SetPlane(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->SetPlane(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRMShadow2_GetOptions(p, a0) (p)->lpVtbl->GetOptions(p, a0)
#define IDirect3DRMShadow2_SetOptions(p, a0) (p)->lpVtbl->SetOptions(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMProgressiveMesh
DECLARE_INTERFACE_(IDirect3DRMProgressiveMesh, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Load)(THIS_ LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(GetLoadStatus)(THIS_ LPD3DRMPMESHLOADSTATUS status) PURE;
  STDMETHOD(SetMinRenderDetail)(THIS_ D3DVALUE value) PURE;
  STDMETHOD(Abort)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetFaceDetail)(THIS_ LPDWORD count) PURE;
  STDMETHOD(GetVertexDetail)(THIS_ LPDWORD count) PURE;
  STDMETHOD(SetFaceDetail)(THIS_ DWORD count) PURE;
  STDMETHOD(SetVertexDetail)(THIS_ DWORD count) PURE;
  STDMETHOD(GetFaceDetailRange)(THIS_ LPDWORD min_count, LPDWORD max_count) PURE;
  STDMETHOD(GetVertexDetailRange)(THIS_ LPDWORD min_count, LPDWORD max_count) PURE;
  STDMETHOD(GetDetail)(THIS_ D3DVALUE FAR *detail) PURE;
  STDMETHOD(SetDetail)(THIS_ D3DVALUE detail) PURE;
  STDMETHOD(RegisterEvents)(THIS_ HANDLE event, DWORD flags, DWORD reserved) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(Duplicate)(THIS_ LPDIRECT3DRMPROGRESSIVEMESH FAR *mesh) PURE;
  STDMETHOD(GetBox)(THIS_ LPD3DRMBOX box) PURE;
  STDMETHOD(SetQuality)(THIS_ D3DRMRENDERQUALITY quality) PURE;
  STDMETHOD(GetQuality)(THIS_ LPD3DRMRENDERQUALITY quality) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMProgressiveMesh_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMProgressiveMesh_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMProgressiveMesh_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMProgressiveMesh_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMProgressiveMesh_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMProgressiveMesh_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMProgressiveMesh_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMProgressiveMesh_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMProgressiveMesh_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMProgressiveMesh_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMProgressiveMesh_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMProgressiveMesh_Load(p, a0, a1, a2, a3, a4) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4)
#define IDirect3DRMProgressiveMesh_GetLoadStatus(p, a0) (p)->lpVtbl->GetLoadStatus(p, a0)
#define IDirect3DRMProgressiveMesh_SetMinRenderDetail(p, a0) (p)->lpVtbl->SetMinRenderDetail(p, a0)
#define IDirect3DRMProgressiveMesh_Abort(p, a0) (p)->lpVtbl->Abort(p, a0)
#define IDirect3DRMProgressiveMesh_GetFaceDetail(p, a0) (p)->lpVtbl->GetFaceDetail(p, a0)
#define IDirect3DRMProgressiveMesh_GetVertexDetail(p, a0) (p)->lpVtbl->GetVertexDetail(p, a0)
#define IDirect3DRMProgressiveMesh_SetFaceDetail(p, a0) (p)->lpVtbl->SetFaceDetail(p, a0)
#define IDirect3DRMProgressiveMesh_SetVertexDetail(p, a0) (p)->lpVtbl->SetVertexDetail(p, a0)
#define IDirect3DRMProgressiveMesh_GetFaceDetailRange(p, a0, a1) (p)->lpVtbl->GetFaceDetailRange(p, a0, a1)
#define IDirect3DRMProgressiveMesh_GetVertexDetailRange(p, a0, a1) (p)->lpVtbl->GetVertexDetailRange(p, a0, a1)
#define IDirect3DRMProgressiveMesh_GetDetail(p, a0) (p)->lpVtbl->GetDetail(p, a0)
#define IDirect3DRMProgressiveMesh_SetDetail(p, a0) (p)->lpVtbl->SetDetail(p, a0)
#define IDirect3DRMProgressiveMesh_RegisterEvents(p, a0, a1, a2) (p)->lpVtbl->RegisterEvents(p, a0, a1, a2)
#define IDirect3DRMProgressiveMesh_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRMProgressiveMesh_Duplicate(p, a0) (p)->lpVtbl->Duplicate(p, a0)
#define IDirect3DRMProgressiveMesh_GetBox(p, a0) (p)->lpVtbl->GetBox(p, a0)
#define IDirect3DRMProgressiveMesh_SetQuality(p, a0) (p)->lpVtbl->SetQuality(p, a0)
#define IDirect3DRMProgressiveMesh_GetQuality(p, a0) (p)->lpVtbl->GetQuality(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMClippedVisual
DECLARE_INTERFACE_(IDirect3DRMClippedVisual, IDirect3DRMVisual) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(Init)(THIS_ LPDIRECT3DRMVISUAL visual) PURE;
  STDMETHOD(AddPlane)(THIS_ LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, LPD3DVECTOR normal, DWORD flags, LPDWORD id) PURE;
  STDMETHOD(DeletePlane)(THIS_ DWORD id, DWORD flags) PURE;
  STDMETHOD(GetPlaneIDs)(THIS_ LPDWORD count, LPDWORD id, DWORD flags) PURE;
  STDMETHOD(GetPlane)(THIS_ DWORD id, LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, LPD3DVECTOR normal, DWORD flags) PURE;
  STDMETHOD(SetPlane)(THIS_ DWORD id, LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, LPD3DVECTOR normal, DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMClippedVisual_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMClippedVisual_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMClippedVisual_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMClippedVisual_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMClippedVisual_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMClippedVisual_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMClippedVisual_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMClippedVisual_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMClippedVisual_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMClippedVisual_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMClippedVisual_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMClippedVisual_Init(p, a0) (p)->lpVtbl->Init(p, a0)
#define IDirect3DRMClippedVisual_AddPlane(p, a0, a1, a2, a3, a4) (p)->lpVtbl->AddPlane(p, a0, a1, a2, a3, a4)
#define IDirect3DRMClippedVisual_DeletePlane(p, a0, a1) (p)->lpVtbl->DeletePlane(p, a0, a1)
#define IDirect3DRMClippedVisual_GetPlaneIDs(p, a0, a1, a2) (p)->lpVtbl->GetPlaneIDs(p, a0, a1, a2)
#define IDirect3DRMClippedVisual_GetPlane(p, a0, a1, a2, a3, a4) (p)->lpVtbl->GetPlane(p, a0, a1, a2, a3, a4)
#define IDirect3DRMClippedVisual_SetPlane(p, a0, a1, a2, a3, a4) (p)->lpVtbl->SetPlane(p, a0, a1, a2, a3, a4)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMInterpolator
DECLARE_INTERFACE_(IDirect3DRMInterpolator, IDirect3DRMObject) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Clone)(THIS_ LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD(AddDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(DeleteDestroyCallback)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(SetAppData)(THIS_ DWORD data) PURE;
  STDMETHOD_(DWORD, GetAppData)(THIS) PURE;
  STDMETHOD(SetName)(THIS_ LPCSTR name) PURE;
  STDMETHOD(GetName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(GetClassName)(THIS_ LPDWORD size, LPSTR name) PURE;
  STDMETHOD(AttachObject)(THIS_ LPDIRECT3DRMOBJECT object) PURE;
  STDMETHOD(GetAttachedObjects)(THIS_ LPDIRECT3DRMOBJECTARRAY FAR *array) PURE;
  STDMETHOD(DetachObject)(THIS_ LPDIRECT3DRMOBJECT object) PURE;
  STDMETHOD(SetIndex)(THIS_ D3DVALUE index) PURE;
  STDMETHOD_(D3DVALUE, GetIndex)(THIS) PURE;
  STDMETHOD(Interpolate)(THIS_ D3DVALUE index, LPDIRECT3DRMOBJECT object, D3DRMINTERPOLATIONOPTIONS options) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMInterpolator_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMInterpolator_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMInterpolator_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMInterpolator_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMInterpolator_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMInterpolator_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMInterpolator_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMInterpolator_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMInterpolator_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMInterpolator_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMInterpolator_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMInterpolator_AttachObject(p, a0) (p)->lpVtbl->AttachObject(p, a0)
#define IDirect3DRMInterpolator_GetAttachedObjects(p, a0) (p)->lpVtbl->GetAttachedObjects(p, a0)
#define IDirect3DRMInterpolator_DetachObject(p, a0) (p)->lpVtbl->DetachObject(p, a0)
#define IDirect3DRMInterpolator_SetIndex(p, a0) (p)->lpVtbl->SetIndex(p, a0)
#define IDirect3DRMInterpolator_GetIndex(p) (p)->lpVtbl->GetIndex(p)
#define IDirect3DRMInterpolator_Interpolate(p, a0, a1, a2) (p)->lpVtbl->Interpolate(p, a0, a1, a2)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMArray
DECLARE_INTERFACE_(IDirect3DRMArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMObjectArray
DECLARE_INTERFACE_(IDirect3DRMObjectArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMOBJECT FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMObjectArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMObjectArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMObjectArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMObjectArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMObjectArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMDeviceArray
DECLARE_INTERFACE_(IDirect3DRMDeviceArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMDEVICE FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMDeviceArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMDeviceArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMDeviceArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMDeviceArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMDeviceArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMViewportArray
DECLARE_INTERFACE_(IDirect3DRMViewportArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMVIEWPORT FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMViewportArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMViewportArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMViewportArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMViewportArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMViewportArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFrameArray
DECLARE_INTERFACE_(IDirect3DRMFrameArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMFRAME FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFrameArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFrameArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFrameArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFrameArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMFrameArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMVisualArray
DECLARE_INTERFACE_(IDirect3DRMVisualArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMVISUAL FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMVisualArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMVisualArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMVisualArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMVisualArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMVisualArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMLightArray
DECLARE_INTERFACE_(IDirect3DRMLightArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMLIGHT FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMLightArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMLightArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMLightArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMLightArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMLightArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMPickedArray
DECLARE_INTERFACE_(IDirect3DRMPickedArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetPick)(THIS_ DWORD index, LPDIRECT3DRMVISUAL FAR *visual, LPDIRECT3DRMFRAMEARRAY FAR *frame_array, LPD3DRMPICKDESC pick_desc) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMPickedArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMPickedArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMPickedArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMPickedArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMPickedArray_GetPick(p, a0, a1, a2, a3) (p)->lpVtbl->GetPick(p, a0, a1, a2, a3)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMFaceArray
DECLARE_INTERFACE_(IDirect3DRMFaceArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMFACE FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMFaceArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMFaceArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMFaceArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMFaceArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMFaceArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMAnimationArray
DECLARE_INTERFACE_(IDirect3DRMAnimationArray, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetElement)(THIS_ DWORD index, LPDIRECT3DRMANIMATION2 FAR *element) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMAnimationArray_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMAnimationArray_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMAnimationArray_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMAnimationArray_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMAnimationArray_GetElement(p, a0, a1) (p)->lpVtbl->GetElement(p, a0, a1)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRMPicked2Array
DECLARE_INTERFACE_(IDirect3DRMPicked2Array, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD_(DWORD, GetSize)(THIS) PURE;
  STDMETHOD(GetPick)(THIS_ DWORD index, LPDIRECT3DRMVISUAL FAR *visual, LPDIRECT3DRMFRAMEARRAY FAR *frame_array, LPD3DRMPICKDESC2 pick_desc) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMPicked2Array_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMPicked2Array_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMPicked2Array_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMPicked2Array_GetSize(p) (p)->lpVtbl->GetSize(p)
#define IDirect3DRMPicked2Array_GetPick(p, a0, a1, a2, a3) (p)->lpVtbl->GetPick(p, a0, a1, a2, a3)
#endif

#ifdef __cplusplus
}
#endif

#endif
