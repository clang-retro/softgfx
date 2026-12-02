/* d3drmwin.h - the window device of Direct3D retained mode, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Direct3D retained mode API
 * reference. tools/gen-d3drm.py writes this file: change the script,
 * not this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef __D3DRMWIN_H__
#define __D3DRMWIN_H__

#include "d3drm.h"

#ifdef __cplusplus
extern "C" {
#endif

DEFINE_GUID(IID_IDirect3DRMWinDevice, 0xC5016CC0, 0xD273, 0x11CE, 0xAC, 0x48, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);

typedef struct IDirect3DRMWinDevice FAR *LPDIRECT3DRMWINDEVICE;

#undef INTERFACE
#define INTERFACE IDirect3DRMWinDevice
DECLARE_INTERFACE_(IDirect3DRMWinDevice, IDirect3DRMObject) {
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
  STDMETHOD(HandlePaint)(THIS_ HDC dc) PURE;
  STDMETHOD(HandleActivate)(THIS_ WORD wparam) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRMWinDevice_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRMWinDevice_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRMWinDevice_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRMWinDevice_Clone(p, a0, a1, a2) (p)->lpVtbl->Clone(p, a0, a1, a2)
#define IDirect3DRMWinDevice_AddDestroyCallback(p, a0, a1) (p)->lpVtbl->AddDestroyCallback(p, a0, a1)
#define IDirect3DRMWinDevice_DeleteDestroyCallback(p, a0, a1) (p)->lpVtbl->DeleteDestroyCallback(p, a0, a1)
#define IDirect3DRMWinDevice_SetAppData(p, a0) (p)->lpVtbl->SetAppData(p, a0)
#define IDirect3DRMWinDevice_GetAppData(p) (p)->lpVtbl->GetAppData(p)
#define IDirect3DRMWinDevice_SetName(p, a0) (p)->lpVtbl->SetName(p, a0)
#define IDirect3DRMWinDevice_GetName(p, a0, a1) (p)->lpVtbl->GetName(p, a0, a1)
#define IDirect3DRMWinDevice_GetClassName(p, a0, a1) (p)->lpVtbl->GetClassName(p, a0, a1)
#define IDirect3DRMWinDevice_HandlePaint(p, a0) (p)->lpVtbl->HandlePaint(p, a0)
#define IDirect3DRMWinDevice_HandleActivate(p, a0) (p)->lpVtbl->HandleActivate(p, a0)
#endif

#ifdef __cplusplus
}
#endif

#endif
