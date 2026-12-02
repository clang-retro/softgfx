/* d3drm.h - Direct3D retained mode of DirectX 3 to 7, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Direct3D retained mode API
 * reference. tools/gen-d3drm.py writes this file: change the script,
 * not this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#ifndef __D3DRM_H__
#define __D3DRM_H__

#include "ddraw.h"
#include "d3drmobj.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The interface IDs of the Direct3DRM object. */
DEFINE_GUID(IID_IDirect3DRM, 0x2BC49361, 0x8327, 0x11CF, 0xAC, 0x4A, 0x00, 0x00, 0xC0, 0x38, 0x25, 0xA1);
DEFINE_GUID(IID_IDirect3DRM2, 0x4516ECC8, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);
DEFINE_GUID(IID_IDirect3DRM3, 0x4516EC83, 0x8F20, 0x11D0, 0x9B, 0x6D, 0x00, 0x00, 0xC0, 0x78, 0x1B, 0xC3);

/* Makes a Direct3DRM object and gives its IDirect3DRM interface. */
HRESULT WINAPI Direct3DRMCreate(LPDIRECT3DRM FAR *d3drm);

/* The error codes. */
#define D3DRM_OK DD_OK
#define MAKE_D3DRMHRESULT(code) MAKE_HRESULT(1, 0x876, (code))
#define D3DRMERR_BADOBJECT MAKE_D3DRMHRESULT(781)
#define D3DRMERR_BADTYPE MAKE_D3DRMHRESULT(782)
#define D3DRMERR_BADALLOC MAKE_D3DRMHRESULT(783)
#define D3DRMERR_FACEUSED MAKE_D3DRMHRESULT(784)
#define D3DRMERR_NOTFOUND MAKE_D3DRMHRESULT(785)
#define D3DRMERR_NOTDONEYET MAKE_D3DRMHRESULT(786)
#define D3DRMERR_FILENOTFOUND MAKE_D3DRMHRESULT(787)
#define D3DRMERR_BADFILE MAKE_D3DRMHRESULT(788)
#define D3DRMERR_BADDEVICE MAKE_D3DRMHRESULT(789)
#define D3DRMERR_BADVALUE MAKE_D3DRMHRESULT(790)
#define D3DRMERR_BADMAJORVERSION MAKE_D3DRMHRESULT(791)
#define D3DRMERR_BADMINORVERSION MAKE_D3DRMHRESULT(792)
#define D3DRMERR_UNABLETOEXECUTE MAKE_D3DRMHRESULT(793)
#define D3DRMERR_LIBRARYNOTFOUND MAKE_D3DRMHRESULT(794)
#define D3DRMERR_INVALIDLIBRARY MAKE_D3DRMHRESULT(795)
#define D3DRMERR_PENDING MAKE_D3DRMHRESULT(796)
#define D3DRMERR_NOTENOUGHDATA MAKE_D3DRMHRESULT(797)
#define D3DRMERR_REQUESTTOOLARGE MAKE_D3DRMHRESULT(798)
#define D3DRMERR_REQUESTTOOSMALL MAKE_D3DRMHRESULT(799)
#define D3DRMERR_CONNECTIONLOST MAKE_D3DRMHRESULT(800)
#define D3DRMERR_LOADABORTED MAKE_D3DRMHRESULT(801)
#define D3DRMERR_NOINTERNET MAKE_D3DRMHRESULT(802)
#define D3DRMERR_BADCACHEFILE MAKE_D3DRMHRESULT(803)
#define D3DRMERR_BOXNOTSET MAKE_D3DRMHRESULT(804)
#define D3DRMERR_BADPMDATA MAKE_D3DRMHRESULT(805)
#define D3DRMERR_CLIENTNOTREGISTERED MAKE_D3DRMHRESULT(806)
#define D3DRMERR_NOTCREATEDFROMDDS MAKE_D3DRMHRESULT(807)
#define D3DRMERR_NOSUCHKEY MAKE_D3DRMHRESULT(808)
#define D3DRMERR_INCOMPATABLEKEY MAKE_D3DRMHRESULT(809)
#define D3DRMERR_ELEMENTINUSE MAKE_D3DRMHRESULT(810)
#define D3DRMERR_TEXTUREFORMATNOTFOUND MAKE_D3DRMHRESULT(811)
#define D3DRMERR_NOTAGGREGATED MAKE_D3DRMHRESULT(812)

#undef INTERFACE
#define INTERFACE IDirect3DRM
DECLARE_INTERFACE_(IDirect3DRM, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateObject)(THIS_ REFCLSID clsid, LPUNKNOWN outer, REFIID iid, LPVOID FAR *out) PURE;
  STDMETHOD(CreateFrame)(THIS_ LPDIRECT3DRMFRAME parent, LPDIRECT3DRMFRAME FAR *frame) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(CreateMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER FAR *mesh_builder) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE FAR *face) PURE;
  STDMETHOD(CreateAnimation)(THIS_ LPDIRECT3DRMANIMATION FAR *animation) PURE;
  STDMETHOD(CreateAnimationSet)(THIS_ LPDIRECT3DRMANIMATIONSET FAR *set) PURE;
  STDMETHOD(CreateTexture)(THIS_ LPD3DRMIMAGE image, LPDIRECT3DRMTEXTURE FAR *texture) PURE;
  STDMETHOD(CreateLight)(THIS_ D3DRMLIGHTTYPE type, D3DCOLOR color, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateLightRGB)(THIS_ D3DRMLIGHTTYPE type, D3DVALUE red, D3DVALUE green, D3DVALUE blue, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateMaterial)(THIS_ D3DVALUE power, LPDIRECT3DRMMATERIAL FAR *material) PURE;
  STDMETHOD(CreateDevice)(THIS_ DWORD width, DWORD height, LPDIRECT3DRMDEVICE FAR *device) PURE;
  STDMETHOD(CreateDeviceFromSurface)(THIS_ LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back, LPDIRECT3DRMDEVICE FAR *device) PURE;
  STDMETHOD(CreateDeviceFromD3D)(THIS_ LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev, LPDIRECT3DRMDEVICE FAR *device) PURE;
  STDMETHOD(CreateDeviceFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height, LPDIRECT3DRMDEVICE FAR *device) PURE;
  STDMETHOD(CreateTextureFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface, LPDIRECT3DRMTEXTURE FAR *texture) PURE;
  STDMETHOD(CreateShadow)(THIS_ LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, LPDIRECT3DRMVISUAL FAR *shadow) PURE;
  STDMETHOD(CreateViewport)(THIS_ LPDIRECT3DRMDEVICE device, LPDIRECT3DRMFRAME camera, DWORD x, DWORD y, DWORD width, DWORD height, LPDIRECT3DRMVIEWPORT FAR *viewport) PURE;
  STDMETHOD(CreateWrap)(THIS_ D3DRMWRAPTYPE type, LPDIRECT3DRMFRAME reference, D3DVALUE ox, D3DVALUE oy, D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv, LPDIRECT3DRMWRAP FAR *wrap) PURE;
  STDMETHOD(CreateUserVisual)(THIS_ D3DRMUSERVISUALCALLBACK cb, LPVOID arg, LPDIRECT3DRMUSERVISUAL FAR *visual) PURE;
  STDMETHOD(LoadTexture)(THIS_ const char FAR *filename, LPDIRECT3DRMTEXTURE FAR *texture) PURE;
  STDMETHOD(LoadTextureFromResource)(THIS_ HRSRC resource, LPDIRECT3DRMTEXTURE FAR *texture) PURE;
  STDMETHOD(SetSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(AddSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(GetSearchPath)(THIS_ DWORD FAR *size, LPSTR path) PURE;
  STDMETHOD(SetDefaultTextureColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetDefaultTextureShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(GetDevices)(THIS_ LPDIRECT3DRMDEVICEARRAY FAR *array) PURE;
  STDMETHOD(GetNamedObject)(THIS_ const char FAR *name, LPDIRECT3DRMOBJECT FAR *object) PURE;
  STDMETHOD(EnumerateObjects)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Load)(THIS_ LPVOID source, LPVOID object_id, LPIID FAR *iids, DWORD iid_count, D3DRMLOADOPTIONS flags, D3DRMLOADCALLBACK load_cb, LPVOID load_cb_ctx, D3DRMLOADTEXTURECALLBACK load_tex_cb, LPVOID load_tex_cb_ctx, LPDIRECT3DRMFRAME parent_frame) PURE;
  STDMETHOD(Tick)(THIS_ D3DVALUE tick) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRM_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRM_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRM_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRM_CreateObject(p, a0, a1, a2, a3) (p)->lpVtbl->CreateObject(p, a0, a1, a2, a3)
#define IDirect3DRM_CreateFrame(p, a0, a1) (p)->lpVtbl->CreateFrame(p, a0, a1)
#define IDirect3DRM_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRM_CreateMeshBuilder(p, a0) (p)->lpVtbl->CreateMeshBuilder(p, a0)
#define IDirect3DRM_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRM_CreateAnimation(p, a0) (p)->lpVtbl->CreateAnimation(p, a0)
#define IDirect3DRM_CreateAnimationSet(p, a0) (p)->lpVtbl->CreateAnimationSet(p, a0)
#define IDirect3DRM_CreateTexture(p, a0, a1) (p)->lpVtbl->CreateTexture(p, a0, a1)
#define IDirect3DRM_CreateLight(p, a0, a1, a2) (p)->lpVtbl->CreateLight(p, a0, a1, a2)
#define IDirect3DRM_CreateLightRGB(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateLightRGB(p, a0, a1, a2, a3, a4)
#define IDirect3DRM_CreateMaterial(p, a0, a1) (p)->lpVtbl->CreateMaterial(p, a0, a1)
#define IDirect3DRM_CreateDevice(p, a0, a1, a2) (p)->lpVtbl->CreateDevice(p, a0, a1, a2)
#define IDirect3DRM_CreateDeviceFromSurface(p, a0, a1, a2, a3) (p)->lpVtbl->CreateDeviceFromSurface(p, a0, a1, a2, a3)
#define IDirect3DRM_CreateDeviceFromD3D(p, a0, a1, a2) (p)->lpVtbl->CreateDeviceFromD3D(p, a0, a1, a2)
#define IDirect3DRM_CreateDeviceFromClipper(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateDeviceFromClipper(p, a0, a1, a2, a3, a4)
#define IDirect3DRM_CreateTextureFromSurface(p, a0, a1) (p)->lpVtbl->CreateTextureFromSurface(p, a0, a1)
#define IDirect3DRM_CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8) (p)->lpVtbl->CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8)
#define IDirect3DRM_CreateViewport(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->CreateViewport(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRM_CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) (p)->lpVtbl->CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)
#define IDirect3DRM_CreateUserVisual(p, a0, a1, a2) (p)->lpVtbl->CreateUserVisual(p, a0, a1, a2)
#define IDirect3DRM_LoadTexture(p, a0, a1) (p)->lpVtbl->LoadTexture(p, a0, a1)
#define IDirect3DRM_LoadTextureFromResource(p, a0, a1) (p)->lpVtbl->LoadTextureFromResource(p, a0, a1)
#define IDirect3DRM_SetSearchPath(p, a0) (p)->lpVtbl->SetSearchPath(p, a0)
#define IDirect3DRM_AddSearchPath(p, a0) (p)->lpVtbl->AddSearchPath(p, a0)
#define IDirect3DRM_GetSearchPath(p, a0, a1) (p)->lpVtbl->GetSearchPath(p, a0, a1)
#define IDirect3DRM_SetDefaultTextureColors(p, a0) (p)->lpVtbl->SetDefaultTextureColors(p, a0)
#define IDirect3DRM_SetDefaultTextureShades(p, a0) (p)->lpVtbl->SetDefaultTextureShades(p, a0)
#define IDirect3DRM_GetDevices(p, a0) (p)->lpVtbl->GetDevices(p, a0)
#define IDirect3DRM_GetNamedObject(p, a0, a1) (p)->lpVtbl->GetNamedObject(p, a0, a1)
#define IDirect3DRM_EnumerateObjects(p, a0, a1) (p)->lpVtbl->EnumerateObjects(p, a0, a1)
#define IDirect3DRM_Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9)
#define IDirect3DRM_Tick(p, a0) (p)->lpVtbl->Tick(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRM2
DECLARE_INTERFACE_(IDirect3DRM2, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateObject)(THIS_ REFCLSID clsid, LPUNKNOWN outer, REFIID iid, LPVOID FAR *out) PURE;
  STDMETHOD(CreateFrame)(THIS_ LPDIRECT3DRMFRAME parent, LPDIRECT3DRMFRAME2 FAR *frame) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(CreateMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER2 FAR *mesh_builder) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE FAR *face) PURE;
  STDMETHOD(CreateAnimation)(THIS_ LPDIRECT3DRMANIMATION FAR *animation) PURE;
  STDMETHOD(CreateAnimationSet)(THIS_ LPDIRECT3DRMANIMATIONSET FAR *set) PURE;
  STDMETHOD(CreateTexture)(THIS_ LPD3DRMIMAGE image, LPDIRECT3DRMTEXTURE2 FAR *texture) PURE;
  STDMETHOD(CreateLight)(THIS_ D3DRMLIGHTTYPE type, D3DCOLOR color, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateLightRGB)(THIS_ D3DRMLIGHTTYPE type, D3DVALUE red, D3DVALUE green, D3DVALUE blue, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateMaterial)(THIS_ D3DVALUE power, LPDIRECT3DRMMATERIAL FAR *material) PURE;
  STDMETHOD(CreateDevice)(THIS_ DWORD width, DWORD height, LPDIRECT3DRMDEVICE2 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromSurface)(THIS_ LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back, LPDIRECT3DRMDEVICE2 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromD3D)(THIS_ LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev, LPDIRECT3DRMDEVICE2 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height, LPDIRECT3DRMDEVICE2 FAR *device) PURE;
  STDMETHOD(CreateTextureFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface, LPDIRECT3DRMTEXTURE2 FAR *texture) PURE;
  STDMETHOD(CreateShadow)(THIS_ LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, LPDIRECT3DRMVISUAL FAR *shadow) PURE;
  STDMETHOD(CreateViewport)(THIS_ LPDIRECT3DRMDEVICE device, LPDIRECT3DRMFRAME camera, DWORD x, DWORD y, DWORD width, DWORD height, LPDIRECT3DRMVIEWPORT FAR *viewport) PURE;
  STDMETHOD(CreateWrap)(THIS_ D3DRMWRAPTYPE type, LPDIRECT3DRMFRAME reference, D3DVALUE ox, D3DVALUE oy, D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv, LPDIRECT3DRMWRAP FAR *wrap) PURE;
  STDMETHOD(CreateUserVisual)(THIS_ D3DRMUSERVISUALCALLBACK cb, LPVOID arg, LPDIRECT3DRMUSERVISUAL FAR *visual) PURE;
  STDMETHOD(LoadTexture)(THIS_ const char FAR *filename, LPDIRECT3DRMTEXTURE2 FAR *texture) PURE;
  STDMETHOD(LoadTextureFromResource)(THIS_ HMODULE module, LPCSTR resource_name, LPCSTR resource_type, LPDIRECT3DRMTEXTURE2 FAR *texture) PURE;
  STDMETHOD(SetSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(AddSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(GetSearchPath)(THIS_ DWORD FAR *size, LPSTR path) PURE;
  STDMETHOD(SetDefaultTextureColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetDefaultTextureShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(GetDevices)(THIS_ LPDIRECT3DRMDEVICEARRAY FAR *array) PURE;
  STDMETHOD(GetNamedObject)(THIS_ const char FAR *name, LPDIRECT3DRMOBJECT FAR *object) PURE;
  STDMETHOD(EnumerateObjects)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Load)(THIS_ LPVOID source, LPVOID object_id, LPIID FAR *iids, DWORD iid_count, D3DRMLOADOPTIONS flags, D3DRMLOADCALLBACK load_cb, LPVOID load_cb_ctx, D3DRMLOADTEXTURECALLBACK load_tex_cb, LPVOID load_tex_cb_ctx, LPDIRECT3DRMFRAME parent_frame) PURE;
  STDMETHOD(Tick)(THIS_ D3DVALUE tick) PURE;
  STDMETHOD(CreateProgressiveMesh)(THIS_ LPDIRECT3DRMPROGRESSIVEMESH FAR *mesh) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRM2_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRM2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRM2_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRM2_CreateObject(p, a0, a1, a2, a3) (p)->lpVtbl->CreateObject(p, a0, a1, a2, a3)
#define IDirect3DRM2_CreateFrame(p, a0, a1) (p)->lpVtbl->CreateFrame(p, a0, a1)
#define IDirect3DRM2_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRM2_CreateMeshBuilder(p, a0) (p)->lpVtbl->CreateMeshBuilder(p, a0)
#define IDirect3DRM2_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRM2_CreateAnimation(p, a0) (p)->lpVtbl->CreateAnimation(p, a0)
#define IDirect3DRM2_CreateAnimationSet(p, a0) (p)->lpVtbl->CreateAnimationSet(p, a0)
#define IDirect3DRM2_CreateTexture(p, a0, a1) (p)->lpVtbl->CreateTexture(p, a0, a1)
#define IDirect3DRM2_CreateLight(p, a0, a1, a2) (p)->lpVtbl->CreateLight(p, a0, a1, a2)
#define IDirect3DRM2_CreateLightRGB(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateLightRGB(p, a0, a1, a2, a3, a4)
#define IDirect3DRM2_CreateMaterial(p, a0, a1) (p)->lpVtbl->CreateMaterial(p, a0, a1)
#define IDirect3DRM2_CreateDevice(p, a0, a1, a2) (p)->lpVtbl->CreateDevice(p, a0, a1, a2)
#define IDirect3DRM2_CreateDeviceFromSurface(p, a0, a1, a2, a3) (p)->lpVtbl->CreateDeviceFromSurface(p, a0, a1, a2, a3)
#define IDirect3DRM2_CreateDeviceFromD3D(p, a0, a1, a2) (p)->lpVtbl->CreateDeviceFromD3D(p, a0, a1, a2)
#define IDirect3DRM2_CreateDeviceFromClipper(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateDeviceFromClipper(p, a0, a1, a2, a3, a4)
#define IDirect3DRM2_CreateTextureFromSurface(p, a0, a1) (p)->lpVtbl->CreateTextureFromSurface(p, a0, a1)
#define IDirect3DRM2_CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8) (p)->lpVtbl->CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8)
#define IDirect3DRM2_CreateViewport(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->CreateViewport(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRM2_CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) (p)->lpVtbl->CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)
#define IDirect3DRM2_CreateUserVisual(p, a0, a1, a2) (p)->lpVtbl->CreateUserVisual(p, a0, a1, a2)
#define IDirect3DRM2_LoadTexture(p, a0, a1) (p)->lpVtbl->LoadTexture(p, a0, a1)
#define IDirect3DRM2_LoadTextureFromResource(p, a0, a1, a2, a3) (p)->lpVtbl->LoadTextureFromResource(p, a0, a1, a2, a3)
#define IDirect3DRM2_SetSearchPath(p, a0) (p)->lpVtbl->SetSearchPath(p, a0)
#define IDirect3DRM2_AddSearchPath(p, a0) (p)->lpVtbl->AddSearchPath(p, a0)
#define IDirect3DRM2_GetSearchPath(p, a0, a1) (p)->lpVtbl->GetSearchPath(p, a0, a1)
#define IDirect3DRM2_SetDefaultTextureColors(p, a0) (p)->lpVtbl->SetDefaultTextureColors(p, a0)
#define IDirect3DRM2_SetDefaultTextureShades(p, a0) (p)->lpVtbl->SetDefaultTextureShades(p, a0)
#define IDirect3DRM2_GetDevices(p, a0) (p)->lpVtbl->GetDevices(p, a0)
#define IDirect3DRM2_GetNamedObject(p, a0, a1) (p)->lpVtbl->GetNamedObject(p, a0, a1)
#define IDirect3DRM2_EnumerateObjects(p, a0, a1) (p)->lpVtbl->EnumerateObjects(p, a0, a1)
#define IDirect3DRM2_Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9)
#define IDirect3DRM2_Tick(p, a0) (p)->lpVtbl->Tick(p, a0)
#define IDirect3DRM2_CreateProgressiveMesh(p, a0) (p)->lpVtbl->CreateProgressiveMesh(p, a0)
#endif

#undef INTERFACE
#define INTERFACE IDirect3DRM3
DECLARE_INTERFACE_(IDirect3DRM3, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR *ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateObject)(THIS_ REFCLSID clsid, LPUNKNOWN outer, REFIID iid, LPVOID FAR *out) PURE;
  STDMETHOD(CreateFrame)(THIS_ LPDIRECT3DRMFRAME3 parent, LPDIRECT3DRMFRAME3 FAR *frame) PURE;
  STDMETHOD(CreateMesh)(THIS_ LPDIRECT3DRMMESH FAR *mesh) PURE;
  STDMETHOD(CreateMeshBuilder)(THIS_ LPDIRECT3DRMMESHBUILDER3 FAR *mesh_builder) PURE;
  STDMETHOD(CreateFace)(THIS_ LPDIRECT3DRMFACE2 FAR *face) PURE;
  STDMETHOD(CreateAnimation)(THIS_ LPDIRECT3DRMANIMATION2 FAR *animation) PURE;
  STDMETHOD(CreateAnimationSet)(THIS_ LPDIRECT3DRMANIMATIONSET2 FAR *set) PURE;
  STDMETHOD(CreateTexture)(THIS_ LPD3DRMIMAGE image, LPDIRECT3DRMTEXTURE3 FAR *texture) PURE;
  STDMETHOD(CreateLight)(THIS_ D3DRMLIGHTTYPE type, D3DCOLOR color, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateLightRGB)(THIS_ D3DRMLIGHTTYPE type, D3DVALUE red, D3DVALUE green, D3DVALUE blue, LPDIRECT3DRMLIGHT FAR *light) PURE;
  STDMETHOD(CreateMaterial)(THIS_ D3DVALUE power, LPDIRECT3DRMMATERIAL2 FAR *material) PURE;
  STDMETHOD(CreateDevice)(THIS_ DWORD width, DWORD height, LPDIRECT3DRMDEVICE3 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromSurface)(THIS_ LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back, LPDIRECT3DRMDEVICE3 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromD3D)(THIS_ LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev, LPDIRECT3DRMDEVICE3 FAR *device) PURE;
  STDMETHOD(CreateDeviceFromClipper)(THIS_ LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height, LPDIRECT3DRMDEVICE3 FAR *device) PURE;
  STDMETHOD(CreateTextureFromSurface)(THIS_ LPDIRECTDRAWSURFACE surface, LPDIRECT3DRMTEXTURE3 FAR *texture) PURE;
  STDMETHOD(CreateShadow)(THIS_ LPUNKNOWN object, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, LPDIRECT3DRMSHADOW2 FAR *shadow) PURE;
  STDMETHOD(CreateViewport)(THIS_ LPDIRECT3DRMDEVICE3 device, LPDIRECT3DRMFRAME3 camera, DWORD x, DWORD y, DWORD width, DWORD height, LPDIRECT3DRMVIEWPORT2 FAR *viewport) PURE;
  STDMETHOD(CreateWrap)(THIS_ D3DRMWRAPTYPE type, LPDIRECT3DRMFRAME3 reference, D3DVALUE ox, D3DVALUE oy, D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv, LPDIRECT3DRMWRAP FAR *wrap) PURE;
  STDMETHOD(CreateUserVisual)(THIS_ D3DRMUSERVISUALCALLBACK cb, LPVOID arg, LPDIRECT3DRMUSERVISUAL FAR *visual) PURE;
  STDMETHOD(LoadTexture)(THIS_ const char FAR *filename, LPDIRECT3DRMTEXTURE3 FAR *texture) PURE;
  STDMETHOD(LoadTextureFromResource)(THIS_ HMODULE module, LPCSTR resource_name, LPCSTR resource_type, LPDIRECT3DRMTEXTURE3 FAR *texture) PURE;
  STDMETHOD(SetSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(AddSearchPath)(THIS_ LPCSTR path) PURE;
  STDMETHOD(GetSearchPath)(THIS_ DWORD FAR *size, LPSTR path) PURE;
  STDMETHOD(SetDefaultTextureColors)(THIS_ DWORD colors) PURE;
  STDMETHOD(SetDefaultTextureShades)(THIS_ DWORD shades) PURE;
  STDMETHOD(GetDevices)(THIS_ LPDIRECT3DRMDEVICEARRAY FAR *array) PURE;
  STDMETHOD(GetNamedObject)(THIS_ const char FAR *name, LPDIRECT3DRMOBJECT FAR *object) PURE;
  STDMETHOD(EnumerateObjects)(THIS_ D3DRMOBJECTCALLBACK cb, LPVOID arg) PURE;
  STDMETHOD(Load)(THIS_ LPVOID source, LPVOID object_id, LPIID FAR *iids, DWORD iid_count, D3DRMLOADOPTIONS flags, D3DRMLOADCALLBACK load_cb, LPVOID load_cb_ctx, D3DRMLOADTEXTURE3CALLBACK load_tex_cb, LPVOID load_tex_cb_ctx, LPDIRECT3DRMFRAME3 parent_frame) PURE;
  STDMETHOD(Tick)(THIS_ D3DVALUE tick) PURE;
  STDMETHOD(CreateProgressiveMesh)(THIS_ LPDIRECT3DRMPROGRESSIVEMESH FAR *mesh) PURE;
  STDMETHOD(RegisterClient)(THIS_ REFGUID guid, LPDWORD id) PURE;
  STDMETHOD(UnregisterClient)(THIS_ REFGUID guid) PURE;
  STDMETHOD(CreateClippedVisual)(THIS_ LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMCLIPPEDVISUAL FAR *clipped_visual) PURE;
  STDMETHOD(SetOptions)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetOptions)(THIS_ LPDWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirect3DRM3_QueryInterface(p, a0, a1) (p)->lpVtbl->QueryInterface(p, a0, a1)
#define IDirect3DRM3_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirect3DRM3_Release(p) (p)->lpVtbl->Release(p)
#define IDirect3DRM3_CreateObject(p, a0, a1, a2, a3) (p)->lpVtbl->CreateObject(p, a0, a1, a2, a3)
#define IDirect3DRM3_CreateFrame(p, a0, a1) (p)->lpVtbl->CreateFrame(p, a0, a1)
#define IDirect3DRM3_CreateMesh(p, a0) (p)->lpVtbl->CreateMesh(p, a0)
#define IDirect3DRM3_CreateMeshBuilder(p, a0) (p)->lpVtbl->CreateMeshBuilder(p, a0)
#define IDirect3DRM3_CreateFace(p, a0) (p)->lpVtbl->CreateFace(p, a0)
#define IDirect3DRM3_CreateAnimation(p, a0) (p)->lpVtbl->CreateAnimation(p, a0)
#define IDirect3DRM3_CreateAnimationSet(p, a0) (p)->lpVtbl->CreateAnimationSet(p, a0)
#define IDirect3DRM3_CreateTexture(p, a0, a1) (p)->lpVtbl->CreateTexture(p, a0, a1)
#define IDirect3DRM3_CreateLight(p, a0, a1, a2) (p)->lpVtbl->CreateLight(p, a0, a1, a2)
#define IDirect3DRM3_CreateLightRGB(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateLightRGB(p, a0, a1, a2, a3, a4)
#define IDirect3DRM3_CreateMaterial(p, a0, a1) (p)->lpVtbl->CreateMaterial(p, a0, a1)
#define IDirect3DRM3_CreateDevice(p, a0, a1, a2) (p)->lpVtbl->CreateDevice(p, a0, a1, a2)
#define IDirect3DRM3_CreateDeviceFromSurface(p, a0, a1, a2, a3) (p)->lpVtbl->CreateDeviceFromSurface(p, a0, a1, a2, a3)
#define IDirect3DRM3_CreateDeviceFromD3D(p, a0, a1, a2) (p)->lpVtbl->CreateDeviceFromD3D(p, a0, a1, a2)
#define IDirect3DRM3_CreateDeviceFromClipper(p, a0, a1, a2, a3, a4) (p)->lpVtbl->CreateDeviceFromClipper(p, a0, a1, a2, a3, a4)
#define IDirect3DRM3_CreateTextureFromSurface(p, a0, a1) (p)->lpVtbl->CreateTextureFromSurface(p, a0, a1)
#define IDirect3DRM3_CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8) (p)->lpVtbl->CreateShadow(p, a0, a1, a2, a3, a4, a5, a6, a7, a8)
#define IDirect3DRM3_CreateViewport(p, a0, a1, a2, a3, a4, a5, a6) (p)->lpVtbl->CreateViewport(p, a0, a1, a2, a3, a4, a5, a6)
#define IDirect3DRM3_CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) (p)->lpVtbl->CreateWrap(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)
#define IDirect3DRM3_CreateUserVisual(p, a0, a1, a2) (p)->lpVtbl->CreateUserVisual(p, a0, a1, a2)
#define IDirect3DRM3_LoadTexture(p, a0, a1) (p)->lpVtbl->LoadTexture(p, a0, a1)
#define IDirect3DRM3_LoadTextureFromResource(p, a0, a1, a2, a3) (p)->lpVtbl->LoadTextureFromResource(p, a0, a1, a2, a3)
#define IDirect3DRM3_SetSearchPath(p, a0) (p)->lpVtbl->SetSearchPath(p, a0)
#define IDirect3DRM3_AddSearchPath(p, a0) (p)->lpVtbl->AddSearchPath(p, a0)
#define IDirect3DRM3_GetSearchPath(p, a0, a1) (p)->lpVtbl->GetSearchPath(p, a0, a1)
#define IDirect3DRM3_SetDefaultTextureColors(p, a0) (p)->lpVtbl->SetDefaultTextureColors(p, a0)
#define IDirect3DRM3_SetDefaultTextureShades(p, a0) (p)->lpVtbl->SetDefaultTextureShades(p, a0)
#define IDirect3DRM3_GetDevices(p, a0) (p)->lpVtbl->GetDevices(p, a0)
#define IDirect3DRM3_GetNamedObject(p, a0, a1) (p)->lpVtbl->GetNamedObject(p, a0, a1)
#define IDirect3DRM3_EnumerateObjects(p, a0, a1) (p)->lpVtbl->EnumerateObjects(p, a0, a1)
#define IDirect3DRM3_Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9) (p)->lpVtbl->Load(p, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9)
#define IDirect3DRM3_Tick(p, a0) (p)->lpVtbl->Tick(p, a0)
#define IDirect3DRM3_CreateProgressiveMesh(p, a0) (p)->lpVtbl->CreateProgressiveMesh(p, a0)
#define IDirect3DRM3_RegisterClient(p, a0, a1) (p)->lpVtbl->RegisterClient(p, a0, a1)
#define IDirect3DRM3_UnregisterClient(p, a0) (p)->lpVtbl->UnregisterClient(p, a0)
#define IDirect3DRM3_CreateClippedVisual(p, a0, a1) (p)->lpVtbl->CreateClippedVisual(p, a0, a1)
#define IDirect3DRM3_SetOptions(p, a0) (p)->lpVtbl->SetOptions(p, a0)
#define IDirect3DRM3_GetOptions(p, a0) (p)->lpVtbl->GetOptions(p, a0)
#endif

#ifdef __cplusplus
}
#endif

#endif
