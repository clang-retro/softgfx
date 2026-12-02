/* thunks.c - the vtables of Direct3D retained mode, for clang-retro
 * softgfx.
 *
 * tools/gen-d3drm.py writes this file: change the script,
 * not this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "d3drm_int.h"

/* IDirect3DRM::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_QueryInterface(IDirect3DRM *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_d3drm, if1)->hdr, a0, a1);
}

/* IDirect3DRM::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM_AddRef(IDirect3DRM *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_d3drm, if1)->hdr);
}

/* IDirect3DRM::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM_Release(IDirect3DRM *This) {
  return rm_obj_Release(&RM_SELF(This, rm_d3drm, if1)->hdr);
}

/* IDirect3DRM::CreateObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateObject(IDirect3DRM *This, REFCLSID a0, LPUNKNOWN a1, REFIID a2, LPVOID FAR * a3) {
  return rm_d3drm_CreateObject(RM_SELF(This, rm_d3drm, if1), a0, a1, a2, a3);
}

/* IDirect3DRM::CreateFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateFrame(IDirect3DRM *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFrame(RM_SELF(This, rm_d3drm, if1), x0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateMesh(IDirect3DRM *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMesh(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateMeshBuilder(IDirect3DRM *This, LPDIRECT3DRMMESHBUILDER FAR * a0) {
  rm_mb *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMeshBuilder(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateFace(IDirect3DRM *This, LPDIRECT3DRMFACE FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFace(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateAnimation(IDirect3DRM *This, LPDIRECT3DRMANIMATION FAR * a0) {
  rm_anim *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimation(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateAnimationSet. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateAnimationSet(IDirect3DRM *This, LPDIRECT3DRMANIMATIONSET FAR * a0) {
  rm_aset *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimationSet(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateTexture(IDirect3DRM *This, LPD3DRMIMAGE a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTexture(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateLight(IDirect3DRM *This, D3DRMLIGHTTYPE a0, D3DCOLOR a1, LPDIRECT3DRMLIGHT FAR * a2) {
  rm_light *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLight(RM_SELF(This, rm_d3drm, if1), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateLightRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateLightRGB(IDirect3DRM *This, D3DRMLIGHTTYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, LPDIRECT3DRMLIGHT FAR * a4) {
  rm_light *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLightRGB(RM_SELF(This, rm_d3drm, if1), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateMaterial(IDirect3DRM *This, D3DVALUE a0, LPDIRECT3DRMMATERIAL FAR * a1) {
  rm_mat *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMaterial(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateDevice(IDirect3DRM *This, DWORD a0, DWORD a1, LPDIRECT3DRMDEVICE FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDevice(RM_SELF(This, rm_d3drm, if1), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateDeviceFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateDeviceFromSurface(IDirect3DRM *This, LPGUID a0, LPDIRECTDRAW a1, LPDIRECTDRAWSURFACE a2, LPDIRECT3DRMDEVICE FAR * a3) {
  rm_dev *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromSurface(RM_SELF(This, rm_d3drm, if1), a0, a1, a2, &x3);
  *a3 = x3 ? &x3->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateDeviceFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateDeviceFromD3D(IDirect3DRM *This, LPDIRECT3D a0, LPDIRECT3DDEVICE a1, LPDIRECT3DRMDEVICE FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromD3D(RM_SELF(This, rm_d3drm, if1), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateDeviceFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateDeviceFromClipper(IDirect3DRM *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3, LPDIRECT3DRMDEVICE FAR * a4) {
  rm_dev *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromClipper(RM_SELF(This, rm_d3drm, if1), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateTextureFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateTextureFromSurface(IDirect3DRM *This, LPDIRECTDRAWSURFACE a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTextureFromSurface(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateShadow. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateShadow(IDirect3DRM *This, LPDIRECT3DRMVISUAL a0, LPDIRECT3DRMLIGHT a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, LPDIRECT3DRMVISUAL FAR * a8) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_light *x1 = (rm_light *)rm_from(a1, RM_KIND_LIGHT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_obj *x8 = NULL;
  if (!a8)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateShadow(RM_SELF(This, rm_d3drm, if1), x0, x1, a2, a3, a4, a5, a6, a7, &x8);
  *a8 = (LPDIRECT3DRMVISUAL)(x8 ? x8->iface : NULL);
  return r;
}

/* IDirect3DRM::CreateViewport. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateViewport(IDirect3DRM *This, LPDIRECT3DRMDEVICE a0, LPDIRECT3DRMFRAME a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, LPDIRECT3DRMVIEWPORT FAR * a6) {
  rm_dev *x0 = (rm_dev *)rm_from(a0, RM_KIND_DEV);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_vp *x6 = NULL;
  if (!a6)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateViewport(RM_SELF(This, rm_d3drm, if1), x0, x1, a2, a3, a4, a5, &x6);
  *a6 = x6 ? &x6->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateWrap. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateWrap(IDirect3DRM *This, D3DRMWRAPTYPE a0, LPDIRECT3DRMFRAME a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, D3DVALUE a8, D3DVALUE a9, D3DVALUE a10, D3DVALUE a11, D3DVALUE a12, D3DVALUE a13, D3DVALUE a14, LPDIRECT3DRMWRAP FAR * a15) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_wrap *x15 = NULL;
  if (!a15)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateWrap(RM_SELF(This, rm_d3drm, if1), a0, x1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, &x15);
  *a15 = x15 ? &x15->if1 : NULL;
  return r;
}

/* IDirect3DRM::CreateUserVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_CreateUserVisual(IDirect3DRM *This, D3DRMUSERVISUALCALLBACK a0, LPVOID a1, LPDIRECT3DRMUSERVISUAL FAR * a2) {
  rm_uvis *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateUserVisual(RM_SELF(This, rm_d3drm, if1), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM::LoadTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_LoadTexture(IDirect3DRM *This, const char FAR * a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTexture(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::LoadTextureFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_LoadTextureFromResource(IDirect3DRM *This, HRSRC a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTextureFromResource(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM::SetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_SetSearchPath(IDirect3DRM *This, LPCSTR a0) {
  return rm_d3drm_SetSearchPath(RM_SELF(This, rm_d3drm, if1), a0);
}

/* IDirect3DRM::AddSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_AddSearchPath(IDirect3DRM *This, LPCSTR a0) {
  return rm_d3drm_AddSearchPath(RM_SELF(This, rm_d3drm, if1), a0);
}

/* IDirect3DRM::GetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_GetSearchPath(IDirect3DRM *This, DWORD FAR * a0, LPSTR a1) {
  return rm_d3drm_GetSearchPath(RM_SELF(This, rm_d3drm, if1), a0, a1);
}

/* IDirect3DRM::SetDefaultTextureColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_SetDefaultTextureColors(IDirect3DRM *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureColors(RM_SELF(This, rm_d3drm, if1), a0);
}

/* IDirect3DRM::SetDefaultTextureShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_SetDefaultTextureShades(IDirect3DRM *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureShades(RM_SELF(This, rm_d3drm, if1), a0);
}

/* IDirect3DRM::GetDevices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_GetDevices(IDirect3DRM *This, LPDIRECT3DRMDEVICEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetDevices(RM_SELF(This, rm_d3drm, if1), &x0);
  *a0 = (LPDIRECT3DRMDEVICEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRM::GetNamedObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_GetNamedObject(IDirect3DRM *This, const char FAR * a0, LPDIRECT3DRMOBJECT FAR * a1) {
  rm_obj *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetNamedObject(RM_SELF(This, rm_d3drm, if1), a0, &x1);
  *a1 = (LPDIRECT3DRMOBJECT)(x1 ? x1->iface : NULL);
  return r;
}

/* IDirect3DRM::EnumerateObjects. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_EnumerateObjects(IDirect3DRM *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_d3drm_EnumerateObjects(RM_SELF(This, rm_d3drm, if1), a0, a1);
}

/* IDirect3DRM::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_Load(IDirect3DRM *This, LPVOID a0, LPVOID a1, LPIID FAR * a2, DWORD a3, D3DRMLOADOPTIONS a4, D3DRMLOADCALLBACK a5, LPVOID a6, D3DRMLOADTEXTURECALLBACK a7, LPVOID a8, LPDIRECT3DRMFRAME a9) {
  rm_frame *x9 = (rm_frame *)rm_from(a9, RM_KIND_FRAME);
  if (a9 && !x9)
    return D3DRMERR_BADOBJECT;
  return rm_d3drm_Load(RM_SELF(This, rm_d3drm, if1), a0, a1, a2, a3, a4, a5, a6, a7, a8, x9);
}

/* IDirect3DRM::Tick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM_Tick(IDirect3DRM *This, D3DVALUE a0) {
  return rm_d3drm_Tick(RM_SELF(This, rm_d3drm, if1), a0);
}

/* IDirect3DRM2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_QueryInterface(IDirect3DRM2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_d3drm, if2)->hdr, a0, a1);
}

/* IDirect3DRM2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM2_AddRef(IDirect3DRM2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_d3drm, if2)->hdr);
}

/* IDirect3DRM2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM2_Release(IDirect3DRM2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_d3drm, if2)->hdr);
}

/* IDirect3DRM2::CreateObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateObject(IDirect3DRM2 *This, REFCLSID a0, LPUNKNOWN a1, REFIID a2, LPVOID FAR * a3) {
  return rm_d3drm_CreateObject(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, a3);
}

/* IDirect3DRM2::CreateFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateFrame(IDirect3DRM2 *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME2 FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFrame(RM_SELF(This, rm_d3drm, if2), x0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateMesh(IDirect3DRM2 *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMesh(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateMeshBuilder(IDirect3DRM2 *This, LPDIRECT3DRMMESHBUILDER2 FAR * a0) {
  rm_mb *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMeshBuilder(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateFace(IDirect3DRM2 *This, LPDIRECT3DRMFACE FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFace(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateAnimation(IDirect3DRM2 *This, LPDIRECT3DRMANIMATION FAR * a0) {
  rm_anim *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimation(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateAnimationSet. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateAnimationSet(IDirect3DRM2 *This, LPDIRECT3DRMANIMATIONSET FAR * a0) {
  rm_aset *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimationSet(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateTexture(IDirect3DRM2 *This, LPD3DRMIMAGE a0, LPDIRECT3DRMTEXTURE2 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTexture(RM_SELF(This, rm_d3drm, if2), a0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateLight(IDirect3DRM2 *This, D3DRMLIGHTTYPE a0, D3DCOLOR a1, LPDIRECT3DRMLIGHT FAR * a2) {
  rm_light *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLight(RM_SELF(This, rm_d3drm, if2), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateLightRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateLightRGB(IDirect3DRM2 *This, D3DRMLIGHTTYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, LPDIRECT3DRMLIGHT FAR * a4) {
  rm_light *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLightRGB(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateMaterial(IDirect3DRM2 *This, D3DVALUE a0, LPDIRECT3DRMMATERIAL FAR * a1) {
  rm_mat *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMaterial(RM_SELF(This, rm_d3drm, if2), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateDevice(IDirect3DRM2 *This, DWORD a0, DWORD a1, LPDIRECT3DRMDEVICE2 FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDevice(RM_SELF(This, rm_d3drm, if2), a0, a1, &x2);
  *a2 = x2 ? &x2->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateDeviceFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateDeviceFromSurface(IDirect3DRM2 *This, LPGUID a0, LPDIRECTDRAW a1, LPDIRECTDRAWSURFACE a2, LPDIRECT3DRMDEVICE2 FAR * a3) {
  rm_dev *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromSurface(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, &x3);
  *a3 = x3 ? &x3->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateDeviceFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateDeviceFromD3D(IDirect3DRM2 *This, LPDIRECT3D2 a0, LPDIRECT3DDEVICE2 a1, LPDIRECT3DRMDEVICE2 FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromD3D2(RM_SELF(This, rm_d3drm, if2), a0, a1, &x2);
  *a2 = x2 ? &x2->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateDeviceFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateDeviceFromClipper(IDirect3DRM2 *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3, LPDIRECT3DRMDEVICE2 FAR * a4) {
  rm_dev *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromClipper(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateTextureFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateTextureFromSurface(IDirect3DRM2 *This, LPDIRECTDRAWSURFACE a0, LPDIRECT3DRMTEXTURE2 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTextureFromSurface(RM_SELF(This, rm_d3drm, if2), a0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRM2::CreateShadow. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateShadow(IDirect3DRM2 *This, LPDIRECT3DRMVISUAL a0, LPDIRECT3DRMLIGHT a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, LPDIRECT3DRMVISUAL FAR * a8) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_light *x1 = (rm_light *)rm_from(a1, RM_KIND_LIGHT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_obj *x8 = NULL;
  if (!a8)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateShadow(RM_SELF(This, rm_d3drm, if2), x0, x1, a2, a3, a4, a5, a6, a7, &x8);
  *a8 = (LPDIRECT3DRMVISUAL)(x8 ? x8->iface : NULL);
  return r;
}

/* IDirect3DRM2::CreateViewport. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateViewport(IDirect3DRM2 *This, LPDIRECT3DRMDEVICE a0, LPDIRECT3DRMFRAME a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, LPDIRECT3DRMVIEWPORT FAR * a6) {
  rm_dev *x0 = (rm_dev *)rm_from(a0, RM_KIND_DEV);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_vp *x6 = NULL;
  if (!a6)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateViewport(RM_SELF(This, rm_d3drm, if2), x0, x1, a2, a3, a4, a5, &x6);
  *a6 = x6 ? &x6->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateWrap. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateWrap(IDirect3DRM2 *This, D3DRMWRAPTYPE a0, LPDIRECT3DRMFRAME a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, D3DVALUE a8, D3DVALUE a9, D3DVALUE a10, D3DVALUE a11, D3DVALUE a12, D3DVALUE a13, D3DVALUE a14, LPDIRECT3DRMWRAP FAR * a15) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_wrap *x15 = NULL;
  if (!a15)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateWrap(RM_SELF(This, rm_d3drm, if2), a0, x1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, &x15);
  *a15 = x15 ? &x15->if1 : NULL;
  return r;
}

/* IDirect3DRM2::CreateUserVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateUserVisual(IDirect3DRM2 *This, D3DRMUSERVISUALCALLBACK a0, LPVOID a1, LPDIRECT3DRMUSERVISUAL FAR * a2) {
  rm_uvis *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateUserVisual(RM_SELF(This, rm_d3drm, if2), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM2::LoadTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_LoadTexture(IDirect3DRM2 *This, const char FAR * a0, LPDIRECT3DRMTEXTURE2 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTexture(RM_SELF(This, rm_d3drm, if2), a0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRM2::LoadTextureFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_LoadTextureFromResource(IDirect3DRM2 *This, HMODULE a0, LPCSTR a1, LPCSTR a2, LPDIRECT3DRMTEXTURE2 FAR * a3) {
  rm_tex *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTextureFromResource2(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, &x3);
  *a3 = x3 ? &x3->if2 : NULL;
  return r;
}

/* IDirect3DRM2::SetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_SetSearchPath(IDirect3DRM2 *This, LPCSTR a0) {
  return rm_d3drm_SetSearchPath(RM_SELF(This, rm_d3drm, if2), a0);
}

/* IDirect3DRM2::AddSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_AddSearchPath(IDirect3DRM2 *This, LPCSTR a0) {
  return rm_d3drm_AddSearchPath(RM_SELF(This, rm_d3drm, if2), a0);
}

/* IDirect3DRM2::GetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_GetSearchPath(IDirect3DRM2 *This, DWORD FAR * a0, LPSTR a1) {
  return rm_d3drm_GetSearchPath(RM_SELF(This, rm_d3drm, if2), a0, a1);
}

/* IDirect3DRM2::SetDefaultTextureColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_SetDefaultTextureColors(IDirect3DRM2 *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureColors(RM_SELF(This, rm_d3drm, if2), a0);
}

/* IDirect3DRM2::SetDefaultTextureShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_SetDefaultTextureShades(IDirect3DRM2 *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureShades(RM_SELF(This, rm_d3drm, if2), a0);
}

/* IDirect3DRM2::GetDevices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_GetDevices(IDirect3DRM2 *This, LPDIRECT3DRMDEVICEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetDevices(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = (LPDIRECT3DRMDEVICEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRM2::GetNamedObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_GetNamedObject(IDirect3DRM2 *This, const char FAR * a0, LPDIRECT3DRMOBJECT FAR * a1) {
  rm_obj *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetNamedObject(RM_SELF(This, rm_d3drm, if2), a0, &x1);
  *a1 = (LPDIRECT3DRMOBJECT)(x1 ? x1->iface : NULL);
  return r;
}

/* IDirect3DRM2::EnumerateObjects. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_EnumerateObjects(IDirect3DRM2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_d3drm_EnumerateObjects(RM_SELF(This, rm_d3drm, if2), a0, a1);
}

/* IDirect3DRM2::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_Load(IDirect3DRM2 *This, LPVOID a0, LPVOID a1, LPIID FAR * a2, DWORD a3, D3DRMLOADOPTIONS a4, D3DRMLOADCALLBACK a5, LPVOID a6, D3DRMLOADTEXTURECALLBACK a7, LPVOID a8, LPDIRECT3DRMFRAME a9) {
  rm_frame *x9 = (rm_frame *)rm_from(a9, RM_KIND_FRAME);
  if (a9 && !x9)
    return D3DRMERR_BADOBJECT;
  return rm_d3drm_Load(RM_SELF(This, rm_d3drm, if2), a0, a1, a2, a3, a4, a5, a6, a7, a8, x9);
}

/* IDirect3DRM2::Tick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_Tick(IDirect3DRM2 *This, D3DVALUE a0) {
  return rm_d3drm_Tick(RM_SELF(This, rm_d3drm, if2), a0);
}

/* IDirect3DRM2::CreateProgressiveMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM2_CreateProgressiveMesh(IDirect3DRM2 *This, LPDIRECT3DRMPROGRESSIVEMESH FAR * a0) {
  rm_pmesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateProgressiveMesh(RM_SELF(This, rm_d3drm, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM3::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_QueryInterface(IDirect3DRM3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_d3drm, if3)->hdr, a0, a1);
}

/* IDirect3DRM3::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM3_AddRef(IDirect3DRM3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_d3drm, if3)->hdr);
}

/* IDirect3DRM3::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRM3_Release(IDirect3DRM3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_d3drm, if3)->hdr);
}

/* IDirect3DRM3::CreateObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateObject(IDirect3DRM3 *This, REFCLSID a0, LPUNKNOWN a1, REFIID a2, LPVOID FAR * a3) {
  return rm_d3drm_CreateObject(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, a3);
}

/* IDirect3DRM3::CreateFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateFrame(IDirect3DRM3 *This, LPDIRECT3DRMFRAME3 a0, LPDIRECT3DRMFRAME3 FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFrame(RM_SELF(This, rm_d3drm, if3), x0, &x1);
  *a1 = x1 ? &x1->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateMesh(IDirect3DRM3 *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMesh(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM3::CreateMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateMeshBuilder(IDirect3DRM3 *This, LPDIRECT3DRMMESHBUILDER3 FAR * a0) {
  rm_mb *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMeshBuilder(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateFace(IDirect3DRM3 *This, LPDIRECT3DRMFACE2 FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateFace(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateAnimation(IDirect3DRM3 *This, LPDIRECT3DRMANIMATION2 FAR * a0) {
  rm_anim *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimation(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateAnimationSet. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateAnimationSet(IDirect3DRM3 *This, LPDIRECT3DRMANIMATIONSET2 FAR * a0) {
  rm_aset *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateAnimationSet(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateTexture(IDirect3DRM3 *This, LPD3DRMIMAGE a0, LPDIRECT3DRMTEXTURE3 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTexture(RM_SELF(This, rm_d3drm, if3), a0, &x1);
  *a1 = x1 ? &x1->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateLight(IDirect3DRM3 *This, D3DRMLIGHTTYPE a0, D3DCOLOR a1, LPDIRECT3DRMLIGHT FAR * a2) {
  rm_light *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLight(RM_SELF(This, rm_d3drm, if3), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM3::CreateLightRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateLightRGB(IDirect3DRM3 *This, D3DRMLIGHTTYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, LPDIRECT3DRMLIGHT FAR * a4) {
  rm_light *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateLightRGB(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if1 : NULL;
  return r;
}

/* IDirect3DRM3::CreateMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateMaterial(IDirect3DRM3 *This, D3DVALUE a0, LPDIRECT3DRMMATERIAL2 FAR * a1) {
  rm_mat *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateMaterial(RM_SELF(This, rm_d3drm, if3), a0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateDevice(IDirect3DRM3 *This, DWORD a0, DWORD a1, LPDIRECT3DRMDEVICE3 FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDevice(RM_SELF(This, rm_d3drm, if3), a0, a1, &x2);
  *a2 = x2 ? &x2->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateDeviceFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateDeviceFromSurface(IDirect3DRM3 *This, LPGUID a0, LPDIRECTDRAW a1, LPDIRECTDRAWSURFACE a2, LPDIRECT3DRMDEVICE3 FAR * a3) {
  rm_dev *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromSurface(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, &x3);
  *a3 = x3 ? &x3->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateDeviceFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateDeviceFromD3D(IDirect3DRM3 *This, LPDIRECT3D2 a0, LPDIRECT3DDEVICE2 a1, LPDIRECT3DRMDEVICE3 FAR * a2) {
  rm_dev *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromD3D2(RM_SELF(This, rm_d3drm, if3), a0, a1, &x2);
  *a2 = x2 ? &x2->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateDeviceFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateDeviceFromClipper(IDirect3DRM3 *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3, LPDIRECT3DRMDEVICE3 FAR * a4) {
  rm_dev *x4 = NULL;
  if (!a4)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateDeviceFromClipper(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, a3, &x4);
  *a4 = x4 ? &x4->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateTextureFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateTextureFromSurface(IDirect3DRM3 *This, LPDIRECTDRAWSURFACE a0, LPDIRECT3DRMTEXTURE3 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateTextureFromSurface(RM_SELF(This, rm_d3drm, if3), a0, &x1);
  *a1 = x1 ? &x1->if3 : NULL;
  return r;
}

/* IDirect3DRM3::CreateShadow. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateShadow(IDirect3DRM3 *This, LPUNKNOWN a0, LPDIRECT3DRMLIGHT a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, LPDIRECT3DRMSHADOW2 FAR * a8) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_light *x1 = (rm_light *)rm_from(a1, RM_KIND_LIGHT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_shadow *x8 = NULL;
  if (!a8)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateShadow3(RM_SELF(This, rm_d3drm, if3), x0, x1, a2, a3, a4, a5, a6, a7, &x8);
  *a8 = x8 ? &x8->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateViewport. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateViewport(IDirect3DRM3 *This, LPDIRECT3DRMDEVICE3 a0, LPDIRECT3DRMFRAME3 a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, LPDIRECT3DRMVIEWPORT2 FAR * a6) {
  rm_dev *x0 = (rm_dev *)rm_from(a0, RM_KIND_DEV);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_vp *x6 = NULL;
  if (!a6)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateViewport(RM_SELF(This, rm_d3drm, if3), x0, x1, a2, a3, a4, a5, &x6);
  *a6 = x6 ? &x6->if2 : NULL;
  return r;
}

/* IDirect3DRM3::CreateWrap. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateWrap(IDirect3DRM3 *This, D3DRMWRAPTYPE a0, LPDIRECT3DRMFRAME3 a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, D3DVALUE a8, D3DVALUE a9, D3DVALUE a10, D3DVALUE a11, D3DVALUE a12, D3DVALUE a13, D3DVALUE a14, LPDIRECT3DRMWRAP FAR * a15) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  rm_wrap *x15 = NULL;
  if (!a15)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateWrap(RM_SELF(This, rm_d3drm, if3), a0, x1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, &x15);
  *a15 = x15 ? &x15->if1 : NULL;
  return r;
}

/* IDirect3DRM3::CreateUserVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateUserVisual(IDirect3DRM3 *This, D3DRMUSERVISUALCALLBACK a0, LPVOID a1, LPDIRECT3DRMUSERVISUAL FAR * a2) {
  rm_uvis *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateUserVisual(RM_SELF(This, rm_d3drm, if3), a0, a1, &x2);
  *a2 = x2 ? &x2->if1 : NULL;
  return r;
}

/* IDirect3DRM3::LoadTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_LoadTexture(IDirect3DRM3 *This, const char FAR * a0, LPDIRECT3DRMTEXTURE3 FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTexture(RM_SELF(This, rm_d3drm, if3), a0, &x1);
  *a1 = x1 ? &x1->if3 : NULL;
  return r;
}

/* IDirect3DRM3::LoadTextureFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_LoadTextureFromResource(IDirect3DRM3 *This, HMODULE a0, LPCSTR a1, LPCSTR a2, LPDIRECT3DRMTEXTURE3 FAR * a3) {
  rm_tex *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_LoadTextureFromResource2(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, &x3);
  *a3 = x3 ? &x3->if3 : NULL;
  return r;
}

/* IDirect3DRM3::SetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_SetSearchPath(IDirect3DRM3 *This, LPCSTR a0) {
  return rm_d3drm_SetSearchPath(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::AddSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_AddSearchPath(IDirect3DRM3 *This, LPCSTR a0) {
  return rm_d3drm_AddSearchPath(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::GetSearchPath. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_GetSearchPath(IDirect3DRM3 *This, DWORD FAR * a0, LPSTR a1) {
  return rm_d3drm_GetSearchPath(RM_SELF(This, rm_d3drm, if3), a0, a1);
}

/* IDirect3DRM3::SetDefaultTextureColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_SetDefaultTextureColors(IDirect3DRM3 *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureColors(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::SetDefaultTextureShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_SetDefaultTextureShades(IDirect3DRM3 *This, DWORD a0) {
  return rm_d3drm_SetDefaultTextureShades(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::GetDevices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_GetDevices(IDirect3DRM3 *This, LPDIRECT3DRMDEVICEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetDevices(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = (LPDIRECT3DRMDEVICEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRM3::GetNamedObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_GetNamedObject(IDirect3DRM3 *This, const char FAR * a0, LPDIRECT3DRMOBJECT FAR * a1) {
  rm_obj *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_GetNamedObject(RM_SELF(This, rm_d3drm, if3), a0, &x1);
  *a1 = (LPDIRECT3DRMOBJECT)(x1 ? x1->iface : NULL);
  return r;
}

/* IDirect3DRM3::EnumerateObjects. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_EnumerateObjects(IDirect3DRM3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_d3drm_EnumerateObjects(RM_SELF(This, rm_d3drm, if3), a0, a1);
}

/* IDirect3DRM3::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_Load(IDirect3DRM3 *This, LPVOID a0, LPVOID a1, LPIID FAR * a2, DWORD a3, D3DRMLOADOPTIONS a4, D3DRMLOADCALLBACK a5, LPVOID a6, D3DRMLOADTEXTURE3CALLBACK a7, LPVOID a8, LPDIRECT3DRMFRAME3 a9) {
  rm_frame *x9 = (rm_frame *)rm_from(a9, RM_KIND_FRAME);
  if (a9 && !x9)
    return D3DRMERR_BADOBJECT;
  return rm_d3drm_Load3(RM_SELF(This, rm_d3drm, if3), a0, a1, a2, a3, a4, a5, a6, a7, a8, x9);
}

/* IDirect3DRM3::Tick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_Tick(IDirect3DRM3 *This, D3DVALUE a0) {
  return rm_d3drm_Tick(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::CreateProgressiveMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateProgressiveMesh(IDirect3DRM3 *This, LPDIRECT3DRMPROGRESSIVEMESH FAR * a0) {
  rm_pmesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateProgressiveMesh(RM_SELF(This, rm_d3drm, if3), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRM3::RegisterClient. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_RegisterClient(IDirect3DRM3 *This, REFGUID a0, LPDWORD a1) {
  return rm_d3drm_RegisterClient(RM_SELF(This, rm_d3drm, if3), a0, a1);
}

/* IDirect3DRM3::UnregisterClient. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_UnregisterClient(IDirect3DRM3 *This, REFGUID a0) {
  return rm_d3drm_UnregisterClient(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::CreateClippedVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_CreateClippedVisual(IDirect3DRM3 *This, LPDIRECT3DRMVISUAL a0, LPDIRECT3DRMCLIPPEDVISUAL FAR * a1) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_clip *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_d3drm_CreateClippedVisual(RM_SELF(This, rm_d3drm, if3), x0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRM3::SetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_SetOptions(IDirect3DRM3 *This, DWORD a0) {
  return rm_d3drm_SetOptions(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRM3::GetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRM3_GetOptions(IDirect3DRM3 *This, LPDWORD a0) {
  return rm_d3drm_GetOptions(RM_SELF(This, rm_d3drm, if3), a0);
}

/* IDirect3DRMDevice::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_QueryInterface(IDirect3DRMDevice *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1);
}

/* IDirect3DRMDevice::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice_AddRef(IDirect3DRMDevice *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_dev, if1)->hdr);
}

/* IDirect3DRMDevice::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice_Release(IDirect3DRMDevice *This) {
  return rm_obj_Release(&RM_SELF(This, rm_dev, if1)->hdr);
}

/* IDirect3DRMDevice::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_Clone(IDirect3DRMDevice *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMDevice::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_AddDestroyCallback(IDirect3DRMDevice *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1);
}

/* IDirect3DRMDevice::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_DeleteDestroyCallback(IDirect3DRMDevice *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1);
}

/* IDirect3DRMDevice::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetAppData(IDirect3DRMDevice *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_dev, if1)->hdr, a0);
}

/* IDirect3DRMDevice::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetAppData(IDirect3DRMDevice *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_dev, if1)->hdr);
}

/* IDirect3DRMDevice::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetName(IDirect3DRMDevice *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_dev, if1)->hdr, a0);
}

/* IDirect3DRMDevice::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_GetName(IDirect3DRMDevice *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1);
}

/* IDirect3DRMDevice::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_GetClassName(IDirect3DRMDevice *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_dev, if1)->hdr, a0, a1);
}

/* IDirect3DRMDevice::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_Init(IDirect3DRMDevice *This, ULONG a0, ULONG a1) {
  return rm_dev_Init(RM_SELF(This, rm_dev, if1), a0, a1);
}

/* IDirect3DRMDevice::InitFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_InitFromD3D(IDirect3DRMDevice *This, LPDIRECT3D a0, LPDIRECT3DDEVICE a1) {
  return rm_dev_InitFromD3D(RM_SELF(This, rm_dev, if1), a0, a1);
}

/* IDirect3DRMDevice::InitFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_InitFromClipper(IDirect3DRMDevice *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3) {
  return rm_dev_InitFromClipper(RM_SELF(This, rm_dev, if1), a0, a1, a2, a3);
}

/* IDirect3DRMDevice::Update. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_Update(IDirect3DRMDevice *This) {
  return rm_dev_Update(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::AddUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_AddUpdateCallback(IDirect3DRMDevice *This, D3DRMUPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_AddUpdateCallback(RM_SELF(This, rm_dev, if1), a0, a1);
}

/* IDirect3DRMDevice::DeleteUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_DeleteUpdateCallback(IDirect3DRMDevice *This, D3DRMUPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_DeleteUpdateCallback(RM_SELF(This, rm_dev, if1), a0, a1);
}

/* IDirect3DRMDevice::SetBufferCount. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetBufferCount(IDirect3DRMDevice *This, DWORD a0) {
  return rm_dev_SetBufferCount(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice::GetBufferCount. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetBufferCount(IDirect3DRMDevice *This) {
  return rm_dev_GetBufferCount(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::SetDither. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetDither(IDirect3DRMDevice *This, BOOL a0) {
  return rm_dev_SetDither(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetShades(IDirect3DRMDevice *This, DWORD a0) {
  return rm_dev_SetShades(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetQuality(IDirect3DRMDevice *This, D3DRMRENDERQUALITY a0) {
  return rm_dev_SetQuality(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice::SetTextureQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_SetTextureQuality(IDirect3DRMDevice *This, D3DRMTEXTUREQUALITY a0) {
  return rm_dev_SetTextureQuality(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice::GetViewports. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_GetViewports(IDirect3DRMDevice *This, LPDIRECT3DRMVIEWPORTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_dev_GetViewports(RM_SELF(This, rm_dev, if1), &x0);
  *a0 = (LPDIRECT3DRMVIEWPORTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMDevice::GetDither. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMDevice_GetDither(IDirect3DRMDevice *This) {
  return rm_dev_GetDither(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetShades(IDirect3DRMDevice *This) {
  return rm_dev_GetShades(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetHeight. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetHeight(IDirect3DRMDevice *This) {
  return rm_dev_GetHeight(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetWidth. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetWidth(IDirect3DRMDevice *This) {
  return rm_dev_GetWidth(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetTrianglesDrawn. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetTrianglesDrawn(IDirect3DRMDevice *This) {
  return rm_dev_GetTrianglesDrawn(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetWireframeOptions. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice_GetWireframeOptions(IDirect3DRMDevice *This) {
  return rm_dev_GetWireframeOptions(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice_GetQuality(IDirect3DRMDevice *This) {
  return rm_dev_GetQuality(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetColorModel. */
static D3DCOLORMODEL STDMETHODCALLTYPE t_IDirect3DRMDevice_GetColorModel(IDirect3DRMDevice *This) {
  return rm_dev_GetColorModel(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetTextureQuality. */
static D3DRMTEXTUREQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice_GetTextureQuality(IDirect3DRMDevice *This) {
  return rm_dev_GetTextureQuality(RM_SELF(This, rm_dev, if1));
}

/* IDirect3DRMDevice::GetDirect3DDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice_GetDirect3DDevice(IDirect3DRMDevice *This, LPDIRECT3DDEVICE FAR * a0) {
  return rm_dev_GetDirect3DDevice(RM_SELF(This, rm_dev, if1), a0);
}

/* IDirect3DRMDevice2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_QueryInterface(IDirect3DRMDevice2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1);
}

/* IDirect3DRMDevice2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice2_AddRef(IDirect3DRMDevice2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_dev, if2)->hdr);
}

/* IDirect3DRMDevice2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice2_Release(IDirect3DRMDevice2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_dev, if2)->hdr);
}

/* IDirect3DRMDevice2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_Clone(IDirect3DRMDevice2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMDevice2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_AddDestroyCallback(IDirect3DRMDevice2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1);
}

/* IDirect3DRMDevice2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_DeleteDestroyCallback(IDirect3DRMDevice2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1);
}

/* IDirect3DRMDevice2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetAppData(IDirect3DRMDevice2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_dev, if2)->hdr, a0);
}

/* IDirect3DRMDevice2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetAppData(IDirect3DRMDevice2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_dev, if2)->hdr);
}

/* IDirect3DRMDevice2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetName(IDirect3DRMDevice2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_dev, if2)->hdr, a0);
}

/* IDirect3DRMDevice2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetName(IDirect3DRMDevice2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1);
}

/* IDirect3DRMDevice2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetClassName(IDirect3DRMDevice2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_dev, if2)->hdr, a0, a1);
}

/* IDirect3DRMDevice2::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_Init(IDirect3DRMDevice2 *This, ULONG a0, ULONG a1) {
  return rm_dev_Init(RM_SELF(This, rm_dev, if2), a0, a1);
}

/* IDirect3DRMDevice2::InitFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_InitFromD3D(IDirect3DRMDevice2 *This, LPDIRECT3D a0, LPDIRECT3DDEVICE a1) {
  return rm_dev_InitFromD3D(RM_SELF(This, rm_dev, if2), a0, a1);
}

/* IDirect3DRMDevice2::InitFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_InitFromClipper(IDirect3DRMDevice2 *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3) {
  return rm_dev_InitFromClipper(RM_SELF(This, rm_dev, if2), a0, a1, a2, a3);
}

/* IDirect3DRMDevice2::Update. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_Update(IDirect3DRMDevice2 *This) {
  return rm_dev_Update(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::AddUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_AddUpdateCallback(IDirect3DRMDevice2 *This, D3DRMUPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_AddUpdateCallback(RM_SELF(This, rm_dev, if2), a0, a1);
}

/* IDirect3DRMDevice2::DeleteUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_DeleteUpdateCallback(IDirect3DRMDevice2 *This, D3DRMUPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_DeleteUpdateCallback(RM_SELF(This, rm_dev, if2), a0, a1);
}

/* IDirect3DRMDevice2::SetBufferCount. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetBufferCount(IDirect3DRMDevice2 *This, DWORD a0) {
  return rm_dev_SetBufferCount(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::GetBufferCount. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetBufferCount(IDirect3DRMDevice2 *This) {
  return rm_dev_GetBufferCount(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::SetDither. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetDither(IDirect3DRMDevice2 *This, BOOL a0) {
  return rm_dev_SetDither(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetShades(IDirect3DRMDevice2 *This, DWORD a0) {
  return rm_dev_SetShades(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetQuality(IDirect3DRMDevice2 *This, D3DRMRENDERQUALITY a0) {
  return rm_dev_SetQuality(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::SetTextureQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetTextureQuality(IDirect3DRMDevice2 *This, D3DRMTEXTUREQUALITY a0) {
  return rm_dev_SetTextureQuality(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::GetViewports. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetViewports(IDirect3DRMDevice2 *This, LPDIRECT3DRMVIEWPORTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_dev_GetViewports(RM_SELF(This, rm_dev, if2), &x0);
  *a0 = (LPDIRECT3DRMVIEWPORTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMDevice2::GetDither. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetDither(IDirect3DRMDevice2 *This) {
  return rm_dev_GetDither(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetShades(IDirect3DRMDevice2 *This) {
  return rm_dev_GetShades(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetHeight. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetHeight(IDirect3DRMDevice2 *This) {
  return rm_dev_GetHeight(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetWidth. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetWidth(IDirect3DRMDevice2 *This) {
  return rm_dev_GetWidth(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetTrianglesDrawn. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetTrianglesDrawn(IDirect3DRMDevice2 *This) {
  return rm_dev_GetTrianglesDrawn(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetWireframeOptions. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetWireframeOptions(IDirect3DRMDevice2 *This) {
  return rm_dev_GetWireframeOptions(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetQuality(IDirect3DRMDevice2 *This) {
  return rm_dev_GetQuality(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetColorModel. */
static D3DCOLORMODEL STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetColorModel(IDirect3DRMDevice2 *This) {
  return rm_dev_GetColorModel(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetTextureQuality. */
static D3DRMTEXTUREQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetTextureQuality(IDirect3DRMDevice2 *This) {
  return rm_dev_GetTextureQuality(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetDirect3DDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetDirect3DDevice(IDirect3DRMDevice2 *This, LPDIRECT3DDEVICE FAR * a0) {
  return rm_dev_GetDirect3DDevice(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::InitFromD3D2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_InitFromD3D2(IDirect3DRMDevice2 *This, LPDIRECT3D2 a0, LPDIRECT3DDEVICE2 a1) {
  return rm_dev_InitFromD3D2(RM_SELF(This, rm_dev, if2), a0, a1);
}

/* IDirect3DRMDevice2::InitFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_InitFromSurface(IDirect3DRMDevice2 *This, LPGUID a0, LPDIRECTDRAW a1, LPDIRECTDRAWSURFACE a2) {
  return rm_dev_InitFromSurface(RM_SELF(This, rm_dev, if2), a0, a1, a2);
}

/* IDirect3DRMDevice2::SetRenderMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_SetRenderMode(IDirect3DRMDevice2 *This, DWORD a0) {
  return rm_dev_SetRenderMode(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice2::GetRenderMode. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetRenderMode(IDirect3DRMDevice2 *This) {
  return rm_dev_GetRenderMode(RM_SELF(This, rm_dev, if2));
}

/* IDirect3DRMDevice2::GetDirect3DDevice2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice2_GetDirect3DDevice2(IDirect3DRMDevice2 *This, LPDIRECT3DDEVICE2 FAR * a0) {
  return rm_dev_GetDirect3DDevice2(RM_SELF(This, rm_dev, if2), a0);
}

/* IDirect3DRMDevice3::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_QueryInterface(IDirect3DRMDevice3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1);
}

/* IDirect3DRMDevice3::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice3_AddRef(IDirect3DRMDevice3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_dev, if3)->hdr);
}

/* IDirect3DRMDevice3::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMDevice3_Release(IDirect3DRMDevice3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_dev, if3)->hdr);
}

/* IDirect3DRMDevice3::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_Clone(IDirect3DRMDevice3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1, a2);
}

/* IDirect3DRMDevice3::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_AddDestroyCallback(IDirect3DRMDevice3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1);
}

/* IDirect3DRMDevice3::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_DeleteDestroyCallback(IDirect3DRMDevice3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1);
}

/* IDirect3DRMDevice3::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetAppData(IDirect3DRMDevice3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_dev, if3)->hdr, a0);
}

/* IDirect3DRMDevice3::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetAppData(IDirect3DRMDevice3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_dev, if3)->hdr);
}

/* IDirect3DRMDevice3::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetName(IDirect3DRMDevice3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_dev, if3)->hdr, a0);
}

/* IDirect3DRMDevice3::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetName(IDirect3DRMDevice3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1);
}

/* IDirect3DRMDevice3::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetClassName(IDirect3DRMDevice3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_dev, if3)->hdr, a0, a1);
}

/* IDirect3DRMDevice3::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_Init(IDirect3DRMDevice3 *This, ULONG a0, ULONG a1) {
  return rm_dev_Init(RM_SELF(This, rm_dev, if3), a0, a1);
}

/* IDirect3DRMDevice3::InitFromD3D. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_InitFromD3D(IDirect3DRMDevice3 *This, LPDIRECT3D a0, LPDIRECT3DDEVICE a1) {
  return rm_dev_InitFromD3D(RM_SELF(This, rm_dev, if3), a0, a1);
}

/* IDirect3DRMDevice3::InitFromClipper. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_InitFromClipper(IDirect3DRMDevice3 *This, LPDIRECTDRAWCLIPPER a0, LPGUID a1, int a2, int a3) {
  return rm_dev_InitFromClipper(RM_SELF(This, rm_dev, if3), a0, a1, a2, a3);
}

/* IDirect3DRMDevice3::Update. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_Update(IDirect3DRMDevice3 *This) {
  return rm_dev_Update(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::AddUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_AddUpdateCallback(IDirect3DRMDevice3 *This, D3DRMDEVICE3UPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_AddUpdateCallback3(RM_SELF(This, rm_dev, if3), a0, a1);
}

/* IDirect3DRMDevice3::DeleteUpdateCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_DeleteUpdateCallback(IDirect3DRMDevice3 *This, D3DRMDEVICE3UPDATECALLBACK a0, LPVOID a1) {
  return rm_dev_DeleteUpdateCallback3(RM_SELF(This, rm_dev, if3), a0, a1);
}

/* IDirect3DRMDevice3::SetBufferCount. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetBufferCount(IDirect3DRMDevice3 *This, DWORD a0) {
  return rm_dev_SetBufferCount(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::GetBufferCount. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetBufferCount(IDirect3DRMDevice3 *This) {
  return rm_dev_GetBufferCount(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::SetDither. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetDither(IDirect3DRMDevice3 *This, BOOL a0) {
  return rm_dev_SetDither(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetShades(IDirect3DRMDevice3 *This, DWORD a0) {
  return rm_dev_SetShades(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetQuality(IDirect3DRMDevice3 *This, D3DRMRENDERQUALITY a0) {
  return rm_dev_SetQuality(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::SetTextureQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetTextureQuality(IDirect3DRMDevice3 *This, D3DRMTEXTUREQUALITY a0) {
  return rm_dev_SetTextureQuality(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::GetViewports. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetViewports(IDirect3DRMDevice3 *This, LPDIRECT3DRMVIEWPORTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_dev_GetViewports(RM_SELF(This, rm_dev, if3), &x0);
  *a0 = (LPDIRECT3DRMVIEWPORTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMDevice3::GetDither. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetDither(IDirect3DRMDevice3 *This) {
  return rm_dev_GetDither(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetShades(IDirect3DRMDevice3 *This) {
  return rm_dev_GetShades(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetHeight. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetHeight(IDirect3DRMDevice3 *This) {
  return rm_dev_GetHeight(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetWidth. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetWidth(IDirect3DRMDevice3 *This) {
  return rm_dev_GetWidth(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetTrianglesDrawn. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetTrianglesDrawn(IDirect3DRMDevice3 *This) {
  return rm_dev_GetTrianglesDrawn(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetWireframeOptions. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetWireframeOptions(IDirect3DRMDevice3 *This) {
  return rm_dev_GetWireframeOptions(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetQuality(IDirect3DRMDevice3 *This) {
  return rm_dev_GetQuality(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetColorModel. */
static D3DCOLORMODEL STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetColorModel(IDirect3DRMDevice3 *This) {
  return rm_dev_GetColorModel(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetTextureQuality. */
static D3DRMTEXTUREQUALITY STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetTextureQuality(IDirect3DRMDevice3 *This) {
  return rm_dev_GetTextureQuality(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetDirect3DDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetDirect3DDevice(IDirect3DRMDevice3 *This, LPDIRECT3DDEVICE FAR * a0) {
  return rm_dev_GetDirect3DDevice(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::InitFromD3D2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_InitFromD3D2(IDirect3DRMDevice3 *This, LPDIRECT3D2 a0, LPDIRECT3DDEVICE2 a1) {
  return rm_dev_InitFromD3D2(RM_SELF(This, rm_dev, if3), a0, a1);
}

/* IDirect3DRMDevice3::InitFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_InitFromSurface(IDirect3DRMDevice3 *This, LPGUID a0, LPDIRECTDRAW a1, LPDIRECTDRAWSURFACE a2) {
  return rm_dev_InitFromSurface(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMDevice3::SetRenderMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetRenderMode(IDirect3DRMDevice3 *This, DWORD a0) {
  return rm_dev_SetRenderMode(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::GetRenderMode. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetRenderMode(IDirect3DRMDevice3 *This) {
  return rm_dev_GetRenderMode(RM_SELF(This, rm_dev, if3));
}

/* IDirect3DRMDevice3::GetDirect3DDevice2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetDirect3DDevice2(IDirect3DRMDevice3 *This, LPDIRECT3DDEVICE2 FAR * a0) {
  return rm_dev_GetDirect3DDevice2(RM_SELF(This, rm_dev, if3), a0);
}

/* IDirect3DRMDevice3::FindPreferredTextureFormat. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_FindPreferredTextureFormat(IDirect3DRMDevice3 *This, DWORD a0, DWORD a1, LPDDPIXELFORMAT a2) {
  return rm_dev_FindPreferredTextureFormat(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMDevice3::RenderStateChange. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_RenderStateChange(IDirect3DRMDevice3 *This, D3DRENDERSTATETYPE a0, DWORD a1, DWORD a2) {
  return rm_dev_RenderStateChange(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMDevice3::LightStateChange. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_LightStateChange(IDirect3DRMDevice3 *This, D3DLIGHTSTATETYPE a0, DWORD a1, DWORD a2) {
  return rm_dev_LightStateChange(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMDevice3::GetStateChangeOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_GetStateChangeOptions(IDirect3DRMDevice3 *This, DWORD a0, DWORD a1, LPDWORD a2) {
  return rm_dev_GetStateChangeOptions(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMDevice3::SetStateChangeOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMDevice3_SetStateChangeOptions(IDirect3DRMDevice3 *This, DWORD a0, DWORD a1, DWORD a2) {
  return rm_dev_SetStateChangeOptions(RM_SELF(This, rm_dev, if3), a0, a1, a2);
}

/* IDirect3DRMWinDevice::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_QueryInterface(IDirect3DRMWinDevice *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1);
}

/* IDirect3DRMWinDevice::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMWinDevice_AddRef(IDirect3DRMWinDevice *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_dev, ifw)->hdr);
}

/* IDirect3DRMWinDevice::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMWinDevice_Release(IDirect3DRMWinDevice *This) {
  return rm_obj_Release(&RM_SELF(This, rm_dev, ifw)->hdr);
}

/* IDirect3DRMWinDevice::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_Clone(IDirect3DRMWinDevice *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1, a2);
}

/* IDirect3DRMWinDevice::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_AddDestroyCallback(IDirect3DRMWinDevice *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1);
}

/* IDirect3DRMWinDevice::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_DeleteDestroyCallback(IDirect3DRMWinDevice *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1);
}

/* IDirect3DRMWinDevice::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_SetAppData(IDirect3DRMWinDevice *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_dev, ifw)->hdr, a0);
}

/* IDirect3DRMWinDevice::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMWinDevice_GetAppData(IDirect3DRMWinDevice *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_dev, ifw)->hdr);
}

/* IDirect3DRMWinDevice::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_SetName(IDirect3DRMWinDevice *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_dev, ifw)->hdr, a0);
}

/* IDirect3DRMWinDevice::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_GetName(IDirect3DRMWinDevice *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1);
}

/* IDirect3DRMWinDevice::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_GetClassName(IDirect3DRMWinDevice *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_dev, ifw)->hdr, a0, a1);
}

/* IDirect3DRMWinDevice::HandlePaint. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_HandlePaint(IDirect3DRMWinDevice *This, HDC a0) {
  return rm_dev_HandlePaint(RM_SELF(This, rm_dev, ifw), a0);
}

/* IDirect3DRMWinDevice::HandleActivate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWinDevice_HandleActivate(IDirect3DRMWinDevice *This, WORD a0) {
  return rm_dev_HandleActivate(RM_SELF(This, rm_dev, ifw), a0);
}

/* IDirect3DRMViewport::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_QueryInterface(IDirect3DRMViewport *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMViewport_AddRef(IDirect3DRMViewport *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_vp, if1)->hdr);
}

/* IDirect3DRMViewport::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMViewport_Release(IDirect3DRMViewport *This) {
  return rm_obj_Release(&RM_SELF(This, rm_vp, if1)->hdr);
}

/* IDirect3DRMViewport::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Clone(IDirect3DRMViewport *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMViewport::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_AddDestroyCallback(IDirect3DRMViewport *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_DeleteDestroyCallback(IDirect3DRMViewport *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetAppData(IDirect3DRMViewport *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_vp, if1)->hdr, a0);
}

/* IDirect3DRMViewport::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport_GetAppData(IDirect3DRMViewport *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_vp, if1)->hdr);
}

/* IDirect3DRMViewport::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetName(IDirect3DRMViewport *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_vp, if1)->hdr, a0);
}

/* IDirect3DRMViewport::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetName(IDirect3DRMViewport *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetClassName(IDirect3DRMViewport *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_vp, if1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Init(IDirect3DRMViewport *This, LPDIRECT3DRMDEVICE a0, LPDIRECT3DRMFRAME a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5) {
  rm_dev *x0 = (rm_dev *)rm_from(a0, RM_KIND_DEV);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_vp_Init(RM_SELF(This, rm_vp, if1), x0, x1, a2, a3, a4, a5);
}

/* IDirect3DRMViewport::Clear. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Clear(IDirect3DRMViewport *This) {
  return rm_vp_Clear(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::Render. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Render(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_vp_Render(RM_SELF(This, rm_vp, if1), x0);
}

/* IDirect3DRMViewport::SetFront. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetFront(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_vp_SetFront(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport::SetBack. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetBack(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_vp_SetBack(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport::SetField. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetField(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_vp_SetField(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport::SetUniformScaling. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetUniformScaling(IDirect3DRMViewport *This, BOOL a0) {
  return rm_vp_SetUniformScaling(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport::SetCamera. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetCamera(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_vp_SetCamera(RM_SELF(This, rm_vp, if1), x0);
}

/* IDirect3DRMViewport::SetProjection. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetProjection(IDirect3DRMViewport *This, D3DRMPROJECTIONTYPE a0) {
  return rm_vp_SetProjection(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport::Transform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Transform(IDirect3DRMViewport *This, D3DRMVECTOR4D FAR * a0, D3DVECTOR FAR * a1) {
  return rm_vp_Transform(RM_SELF(This, rm_vp, if1), a0, a1);
}

/* IDirect3DRMViewport::InverseTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_InverseTransform(IDirect3DRMViewport *This, D3DVECTOR FAR * a0, D3DRMVECTOR4D FAR * a1) {
  return rm_vp_InverseTransform(RM_SELF(This, rm_vp, if1), a0, a1);
}

/* IDirect3DRMViewport::Configure. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Configure(IDirect3DRMViewport *This, LONG a0, LONG a1, DWORD a2, DWORD a3) {
  return rm_vp_Configure(RM_SELF(This, rm_vp, if1), a0, a1, a2, a3);
}

/* IDirect3DRMViewport::ForceUpdate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_ForceUpdate(IDirect3DRMViewport *This, DWORD a0, DWORD a1, DWORD a2, DWORD a3) {
  return rm_vp_ForceUpdate(RM_SELF(This, rm_vp, if1), a0, a1, a2, a3);
}

/* IDirect3DRMViewport::SetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_SetPlane(IDirect3DRMViewport *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_vp_SetPlane(RM_SELF(This, rm_vp, if1), a0, a1, a2, a3);
}

/* IDirect3DRMViewport::GetCamera. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetCamera(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_GetCamera(RM_SELF(This, rm_vp, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMViewport::GetDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetDevice(IDirect3DRMViewport *This, LPDIRECT3DRMDEVICE FAR * a0) {
  rm_dev *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_GetDevice(RM_SELF(This, rm_vp, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMViewport::GetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetPlane(IDirect3DRMViewport *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2, D3DVALUE FAR * a3) {
  return rm_vp_GetPlane(RM_SELF(This, rm_vp, if1), a0, a1, a2, a3);
}

/* IDirect3DRMViewport::Pick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_Pick(IDirect3DRMViewport *This, LONG a0, LONG a1, LPDIRECT3DRMPICKEDARRAY FAR * a2) {
  rm_array *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_Pick(RM_SELF(This, rm_vp, if1), a0, a1, &x2);
  *a2 = (LPDIRECT3DRMPICKEDARRAY)(x2 ? (void *)&x2->iface : NULL);
  return r;
}

/* IDirect3DRMViewport::GetUniformScaling. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMViewport_GetUniformScaling(IDirect3DRMViewport *This) {
  return rm_vp_GetUniformScaling(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetX. */
static LONG STDMETHODCALLTYPE t_IDirect3DRMViewport_GetX(IDirect3DRMViewport *This) {
  return rm_vp_GetX(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetY. */
static LONG STDMETHODCALLTYPE t_IDirect3DRMViewport_GetY(IDirect3DRMViewport *This) {
  return rm_vp_GetY(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetWidth. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport_GetWidth(IDirect3DRMViewport *This) {
  return rm_vp_GetWidth(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetHeight. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport_GetHeight(IDirect3DRMViewport *This) {
  return rm_vp_GetHeight(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetField. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport_GetField(IDirect3DRMViewport *This) {
  return rm_vp_GetField(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetBack. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport_GetBack(IDirect3DRMViewport *This) {
  return rm_vp_GetBack(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetFront. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport_GetFront(IDirect3DRMViewport *This) {
  return rm_vp_GetFront(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetProjection. */
static D3DRMPROJECTIONTYPE STDMETHODCALLTYPE t_IDirect3DRMViewport_GetProjection(IDirect3DRMViewport *This) {
  return rm_vp_GetProjection(RM_SELF(This, rm_vp, if1));
}

/* IDirect3DRMViewport::GetDirect3DViewport. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport_GetDirect3DViewport(IDirect3DRMViewport *This, LPDIRECT3DVIEWPORT FAR * a0) {
  return rm_vp_GetDirect3DViewport(RM_SELF(This, rm_vp, if1), a0);
}

/* IDirect3DRMViewport2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_QueryInterface(IDirect3DRMViewport2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMViewport2_AddRef(IDirect3DRMViewport2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_vp, if2)->hdr);
}

/* IDirect3DRMViewport2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMViewport2_Release(IDirect3DRMViewport2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_vp, if2)->hdr);
}

/* IDirect3DRMViewport2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Clone(IDirect3DRMViewport2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMViewport2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_AddDestroyCallback(IDirect3DRMViewport2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_DeleteDestroyCallback(IDirect3DRMViewport2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetAppData(IDirect3DRMViewport2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_vp, if2)->hdr, a0);
}

/* IDirect3DRMViewport2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetAppData(IDirect3DRMViewport2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_vp, if2)->hdr);
}

/* IDirect3DRMViewport2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetName(IDirect3DRMViewport2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_vp, if2)->hdr, a0);
}

/* IDirect3DRMViewport2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetName(IDirect3DRMViewport2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetClassName(IDirect3DRMViewport2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_vp, if2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Init(IDirect3DRMViewport2 *This, LPDIRECT3DRMDEVICE3 a0, LPDIRECT3DRMFRAME3 a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5) {
  rm_dev *x0 = (rm_dev *)rm_from(a0, RM_KIND_DEV);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_vp_Init(RM_SELF(This, rm_vp, if2), x0, x1, a2, a3, a4, a5);
}

/* IDirect3DRMViewport2::Clear. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Clear(IDirect3DRMViewport2 *This, DWORD a0) {
  return rm_vp_Clear2(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::Render. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Render(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_vp_Render(RM_SELF(This, rm_vp, if2), x0);
}

/* IDirect3DRMViewport2::SetFront. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetFront(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_vp_SetFront(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::SetBack. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetBack(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_vp_SetBack(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::SetField. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetField(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_vp_SetField(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::SetUniformScaling. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetUniformScaling(IDirect3DRMViewport2 *This, BOOL a0) {
  return rm_vp_SetUniformScaling(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::SetCamera. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetCamera(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_vp_SetCamera(RM_SELF(This, rm_vp, if2), x0);
}

/* IDirect3DRMViewport2::SetProjection. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetProjection(IDirect3DRMViewport2 *This, D3DRMPROJECTIONTYPE a0) {
  return rm_vp_SetProjection(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMViewport2::Transform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Transform(IDirect3DRMViewport2 *This, D3DRMVECTOR4D FAR * a0, D3DVECTOR FAR * a1) {
  return rm_vp_Transform(RM_SELF(This, rm_vp, if2), a0, a1);
}

/* IDirect3DRMViewport2::InverseTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_InverseTransform(IDirect3DRMViewport2 *This, D3DVECTOR FAR * a0, D3DRMVECTOR4D FAR * a1) {
  return rm_vp_InverseTransform(RM_SELF(This, rm_vp, if2), a0, a1);
}

/* IDirect3DRMViewport2::Configure. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Configure(IDirect3DRMViewport2 *This, LONG a0, LONG a1, DWORD a2, DWORD a3) {
  return rm_vp_Configure(RM_SELF(This, rm_vp, if2), a0, a1, a2, a3);
}

/* IDirect3DRMViewport2::ForceUpdate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_ForceUpdate(IDirect3DRMViewport2 *This, DWORD a0, DWORD a1, DWORD a2, DWORD a3) {
  return rm_vp_ForceUpdate(RM_SELF(This, rm_vp, if2), a0, a1, a2, a3);
}

/* IDirect3DRMViewport2::SetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_SetPlane(IDirect3DRMViewport2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_vp_SetPlane(RM_SELF(This, rm_vp, if2), a0, a1, a2, a3);
}

/* IDirect3DRMViewport2::GetCamera. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetCamera(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_GetCamera(RM_SELF(This, rm_vp, if2), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMViewport2::GetDevice. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetDevice(IDirect3DRMViewport2 *This, LPDIRECT3DRMDEVICE3 FAR * a0) {
  rm_dev *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_GetDevice(RM_SELF(This, rm_vp, if2), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMViewport2::GetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetPlane(IDirect3DRMViewport2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2, D3DVALUE FAR * a3) {
  return rm_vp_GetPlane(RM_SELF(This, rm_vp, if2), a0, a1, a2, a3);
}

/* IDirect3DRMViewport2::Pick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_Pick(IDirect3DRMViewport2 *This, LONG a0, LONG a1, LPDIRECT3DRMPICKEDARRAY FAR * a2) {
  rm_array *x2 = NULL;
  if (!a2)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_vp_Pick(RM_SELF(This, rm_vp, if2), a0, a1, &x2);
  *a2 = (LPDIRECT3DRMPICKEDARRAY)(x2 ? (void *)&x2->iface : NULL);
  return r;
}

/* IDirect3DRMViewport2::GetUniformScaling. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetUniformScaling(IDirect3DRMViewport2 *This) {
  return rm_vp_GetUniformScaling(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetX. */
static LONG STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetX(IDirect3DRMViewport2 *This) {
  return rm_vp_GetX(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetY. */
static LONG STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetY(IDirect3DRMViewport2 *This) {
  return rm_vp_GetY(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetWidth. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetWidth(IDirect3DRMViewport2 *This) {
  return rm_vp_GetWidth(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetHeight. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetHeight(IDirect3DRMViewport2 *This) {
  return rm_vp_GetHeight(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetField. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetField(IDirect3DRMViewport2 *This) {
  return rm_vp_GetField(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetBack. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetBack(IDirect3DRMViewport2 *This) {
  return rm_vp_GetBack(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetFront. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetFront(IDirect3DRMViewport2 *This) {
  return rm_vp_GetFront(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetProjection. */
static D3DRMPROJECTIONTYPE STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetProjection(IDirect3DRMViewport2 *This) {
  return rm_vp_GetProjection(RM_SELF(This, rm_vp, if2));
}

/* IDirect3DRMViewport2::GetDirect3DViewport. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMViewport2_GetDirect3DViewport(IDirect3DRMViewport2 *This, LPDIRECT3DVIEWPORT FAR * a0) {
  return rm_vp_GetDirect3DViewport(RM_SELF(This, rm_vp, if2), a0);
}

/* IDirect3DRMFrame::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_QueryInterface(IDirect3DRMFrame *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame_AddRef(IDirect3DRMFrame *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_frame, if1)->hdr);
}

/* IDirect3DRMFrame::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame_Release(IDirect3DRMFrame *This) {
  return rm_obj_Release(&RM_SELF(This, rm_frame, if1)->hdr);
}

/* IDirect3DRMFrame::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_Clone(IDirect3DRMFrame *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddDestroyCallback(IDirect3DRMFrame *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_DeleteDestroyCallback(IDirect3DRMFrame *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetAppData(IDirect3DRMFrame *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_frame, if1)->hdr, a0);
}

/* IDirect3DRMFrame::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMFrame_GetAppData(IDirect3DRMFrame *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_frame, if1)->hdr);
}

/* IDirect3DRMFrame::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetName(IDirect3DRMFrame *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_frame, if1)->hdr, a0);
}

/* IDirect3DRMFrame::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetName(IDirect3DRMFrame *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetClassName(IDirect3DRMFrame *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_frame, if1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::AddChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddChild(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddChild(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::AddLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddLight(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddLight(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::AddMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddMoveCallback(IDirect3DRMFrame *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  return rm_frame_AddMoveCallback(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::AddTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddTransform(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  return rm_frame_AddTransform(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::AddTranslation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddTranslation(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddTranslation(RM_SELF(This, rm_frame, if1), a0, a1, a2, a3);
}

/* IDirect3DRMFrame::AddScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddScale(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddScale(RM_SELF(This, rm_frame, if1), a0, a1, a2, a3);
}

/* IDirect3DRMFrame::AddRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddRotation(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  return rm_frame_AddRotation(RM_SELF(This, rm_frame, if1), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::AddVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_AddVisual(IDirect3DRMFrame *This, LPDIRECT3DRMVISUAL a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddVisual(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::GetChildren. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetChildren(IDirect3DRMFrame *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetChildren(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = (LPDIRECT3DRMFRAMEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame_GetColor(IDirect3DRMFrame *This) {
  return rm_frame_GetColor(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetLights. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetLights(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetLights(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = (LPDIRECT3DRMLIGHTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame::GetMaterialMode. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE t_IDirect3DRMFrame_GetMaterialMode(IDirect3DRMFrame *This) {
  return rm_frame_GetMaterialMode(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetParent. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetParent(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetParent(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame::GetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetPosition(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetPosition(RM_SELF(This, rm_frame, if1), x0, a1);
}

/* IDirect3DRMFrame::GetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetRotation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetRotation(RM_SELF(This, rm_frame, if1), x0, a1, a2);
}

/* IDirect3DRMFrame::GetScene. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetScene(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetScene(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame::GetSortMode. */
static D3DRMSORTMODE STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSortMode(IDirect3DRMFrame *This) {
  return rm_frame_GetSortMode(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetTexture(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE FAR * a0) {
  rm_tex *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetTexture(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame::GetTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetTransform(IDirect3DRMFrame *This, D3DRMMATRIX4D a0) {
  return rm_frame_GetTransform(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::GetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetVelocity(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, BOOL a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetVelocity(RM_SELF(This, rm_frame, if1), x0, a1, a2);
}

/* IDirect3DRMFrame::GetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetOrientation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetOrientation(RM_SELF(This, rm_frame, if1), x0, a1, a2);
}

/* IDirect3DRMFrame::GetVisuals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetVisuals(IDirect3DRMFrame *This, LPDIRECT3DRMVISUALARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetVisuals(RM_SELF(This, rm_frame, if1), &x0);
  *a0 = (LPDIRECT3DRMVISUALARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame::GetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetTextureTopology(IDirect3DRMFrame *This, BOOL FAR * a0, BOOL FAR * a1) {
  return rm_frame_GetTextureTopology(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::InverseTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_InverseTransform(IDirect3DRMFrame *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_InverseTransform(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_Load(IDirect3DRMFrame *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  return rm_frame_Load(RM_SELF(This, rm_frame, if1), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::LookAt. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_LookAt(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME a1, D3DRMFRAMECONSTRAINT a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_frame_LookAt(RM_SELF(This, rm_frame, if1), x0, x1, a2);
}

/* IDirect3DRMFrame::Move. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_Move(IDirect3DRMFrame *This, D3DVALUE a0) {
  return rm_frame_Move(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::DeleteChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_DeleteChild(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteChild(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::DeleteLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_DeleteLight(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteLight(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::DeleteMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_DeleteMoveCallback(IDirect3DRMFrame *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  return rm_frame_DeleteMoveCallback(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::DeleteVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_DeleteVisual(IDirect3DRMFrame *This, LPDIRECT3DRMVISUAL a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteVisual(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::GetSceneBackground. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneBackground(IDirect3DRMFrame *This) {
  return rm_frame_GetSceneBackground(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneBackgroundDepth(IDirect3DRMFrame *This, LPDIRECTDRAWSURFACE FAR * a0) {
  return rm_frame_GetSceneBackgroundDepth(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::GetSceneFogColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneFogColor(IDirect3DRMFrame *This) {
  return rm_frame_GetSceneFogColor(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetSceneFogEnable. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneFogEnable(IDirect3DRMFrame *This) {
  return rm_frame_GetSceneFogEnable(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetSceneFogMode. */
static D3DRMFOGMODE STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneFogMode(IDirect3DRMFrame *This) {
  return rm_frame_GetSceneFogMode(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::GetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_GetSceneFogParams(IDirect3DRMFrame *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_frame_GetSceneFogParams(RM_SELF(This, rm_frame, if1), a0, a1, a2);
}

/* IDirect3DRMFrame::SetSceneBackground. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneBackground(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_frame_SetSceneBackground(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetSceneBackgroundRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneBackgroundRGB(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneBackgroundRGB(RM_SELF(This, rm_frame, if1), a0, a1, a2);
}

/* IDirect3DRMFrame::SetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneBackgroundDepth(IDirect3DRMFrame *This, LPDIRECTDRAWSURFACE a0) {
  return rm_frame_SetSceneBackgroundDepth(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetSceneBackgroundImage. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneBackgroundImage(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetSceneBackgroundImage(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::SetSceneFogEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneFogEnable(IDirect3DRMFrame *This, BOOL a0) {
  return rm_frame_SetSceneFogEnable(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetSceneFogColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneFogColor(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_frame_SetSceneFogColor(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetSceneFogMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneFogMode(IDirect3DRMFrame *This, D3DRMFOGMODE a0) {
  return rm_frame_SetSceneFogMode(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSceneFogParams(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneFogParams(RM_SELF(This, rm_frame, if1), a0, a1, a2);
}

/* IDirect3DRMFrame::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetColor(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_frame_SetColor(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetColorRGB(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetColorRGB(RM_SELF(This, rm_frame, if1), a0, a1, a2);
}

/* IDirect3DRMFrame::GetZbufferMode. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE t_IDirect3DRMFrame_GetZbufferMode(IDirect3DRMFrame *This) {
  return rm_frame_GetZbufferMode(RM_SELF(This, rm_frame, if1));
}

/* IDirect3DRMFrame::SetMaterialMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetMaterialMode(IDirect3DRMFrame *This, D3DRMMATERIALMODE a0) {
  return rm_frame_SetMaterialMode(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetOrientation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetOrientation(RM_SELF(This, rm_frame, if1), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame::SetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetPosition(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetPosition(RM_SELF(This, rm_frame, if1), x0, a1, a2, a3);
}

/* IDirect3DRMFrame::SetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetRotation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetRotation(RM_SELF(This, rm_frame, if1), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::SetSortMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetSortMode(IDirect3DRMFrame *This, D3DRMSORTMODE a0) {
  return rm_frame_SetSortMode(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetTexture(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetTexture(RM_SELF(This, rm_frame, if1), x0);
}

/* IDirect3DRMFrame::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetTextureTopology(IDirect3DRMFrame *This, BOOL a0, BOOL a1) {
  return rm_frame_SetTextureTopology(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame::SetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetVelocity(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetVelocity(RM_SELF(This, rm_frame, if1), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::SetZbufferMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_SetZbufferMode(IDirect3DRMFrame *This, D3DRMZBUFFERMODE a0) {
  return rm_frame_SetZbufferMode(RM_SELF(This, rm_frame, if1), a0);
}

/* IDirect3DRMFrame::Transform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame_Transform(IDirect3DRMFrame *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_Transform(RM_SELF(This, rm_frame, if1), a0, a1);
}

/* IDirect3DRMFrame2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_QueryInterface(IDirect3DRMFrame2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddRef(IDirect3DRMFrame2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_frame, if2)->hdr);
}

/* IDirect3DRMFrame2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame2_Release(IDirect3DRMFrame2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_frame, if2)->hdr);
}

/* IDirect3DRMFrame2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_Clone(IDirect3DRMFrame2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddDestroyCallback(IDirect3DRMFrame2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_DeleteDestroyCallback(IDirect3DRMFrame2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetAppData(IDirect3DRMFrame2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_frame, if2)->hdr, a0);
}

/* IDirect3DRMFrame2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetAppData(IDirect3DRMFrame2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_frame, if2)->hdr);
}

/* IDirect3DRMFrame2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetName(IDirect3DRMFrame2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_frame, if2)->hdr, a0);
}

/* IDirect3DRMFrame2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetName(IDirect3DRMFrame2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetClassName(IDirect3DRMFrame2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_frame, if2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::AddChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddChild(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddChild(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::AddLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddLight(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddLight(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::AddMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddMoveCallback(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  return rm_frame_AddMoveCallback(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::AddTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddTransform(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  return rm_frame_AddTransform(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::AddTranslation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddTranslation(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddTranslation(RM_SELF(This, rm_frame, if2), a0, a1, a2, a3);
}

/* IDirect3DRMFrame2::AddScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddScale(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddScale(RM_SELF(This, rm_frame, if2), a0, a1, a2, a3);
}

/* IDirect3DRMFrame2::AddRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddRotation(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  return rm_frame_AddRotation(RM_SELF(This, rm_frame, if2), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::AddVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddVisual(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUAL a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddVisual(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::GetChildren. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetChildren(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetChildren(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = (LPDIRECT3DRMFRAMEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame2::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetColor(IDirect3DRMFrame2 *This) {
  return rm_frame_GetColor(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetLights. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetLights(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetLights(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = (LPDIRECT3DRMLIGHTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame2::GetMaterialMode. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetMaterialMode(IDirect3DRMFrame2 *This) {
  return rm_frame_GetMaterialMode(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetParent. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetParent(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetParent(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame2::GetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetPosition(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetPosition(RM_SELF(This, rm_frame, if2), x0, a1);
}

/* IDirect3DRMFrame2::GetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetRotation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetRotation(RM_SELF(This, rm_frame, if2), x0, a1, a2);
}

/* IDirect3DRMFrame2::GetScene. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetScene(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetScene(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame2::GetSortMode. */
static D3DRMSORTMODE STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSortMode(IDirect3DRMFrame2 *This) {
  return rm_frame_GetSortMode(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetTexture(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE FAR * a0) {
  rm_tex *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetTexture(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame2::GetTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetTransform(IDirect3DRMFrame2 *This, D3DRMMATRIX4D a0) {
  return rm_frame_GetTransform(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::GetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetVelocity(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, BOOL a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetVelocity(RM_SELF(This, rm_frame, if2), x0, a1, a2);
}

/* IDirect3DRMFrame2::GetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetOrientation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetOrientation(RM_SELF(This, rm_frame, if2), x0, a1, a2);
}

/* IDirect3DRMFrame2::GetVisuals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetVisuals(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUALARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetVisuals(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = (LPDIRECT3DRMVISUALARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame2::GetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetTextureTopology(IDirect3DRMFrame2 *This, BOOL FAR * a0, BOOL FAR * a1) {
  return rm_frame_GetTextureTopology(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::InverseTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_InverseTransform(IDirect3DRMFrame2 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_InverseTransform(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_Load(IDirect3DRMFrame2 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  return rm_frame_Load(RM_SELF(This, rm_frame, if2), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::LookAt. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_LookAt(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME a1, D3DRMFRAMECONSTRAINT a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_frame_LookAt(RM_SELF(This, rm_frame, if2), x0, x1, a2);
}

/* IDirect3DRMFrame2::Move. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_Move(IDirect3DRMFrame2 *This, D3DVALUE a0) {
  return rm_frame_Move(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::DeleteChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_DeleteChild(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteChild(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::DeleteLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_DeleteLight(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteLight(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::DeleteMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_DeleteMoveCallback(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  return rm_frame_DeleteMoveCallback(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::DeleteVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_DeleteVisual(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUAL a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteVisual(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::GetSceneBackground. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneBackground(IDirect3DRMFrame2 *This) {
  return rm_frame_GetSceneBackground(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneBackgroundDepth(IDirect3DRMFrame2 *This, LPDIRECTDRAWSURFACE FAR * a0) {
  return rm_frame_GetSceneBackgroundDepth(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::GetSceneFogColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneFogColor(IDirect3DRMFrame2 *This) {
  return rm_frame_GetSceneFogColor(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetSceneFogEnable. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneFogEnable(IDirect3DRMFrame2 *This) {
  return rm_frame_GetSceneFogEnable(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetSceneFogMode. */
static D3DRMFOGMODE STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneFogMode(IDirect3DRMFrame2 *This) {
  return rm_frame_GetSceneFogMode(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetSceneFogParams(IDirect3DRMFrame2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_frame_GetSceneFogParams(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame2::SetSceneBackground. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneBackground(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_frame_SetSceneBackground(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetSceneBackgroundRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneBackgroundRGB(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneBackgroundRGB(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame2::SetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneBackgroundDepth(IDirect3DRMFrame2 *This, LPDIRECTDRAWSURFACE a0) {
  return rm_frame_SetSceneBackgroundDepth(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetSceneBackgroundImage. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneBackgroundImage(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetSceneBackgroundImage(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::SetSceneFogEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneFogEnable(IDirect3DRMFrame2 *This, BOOL a0) {
  return rm_frame_SetSceneFogEnable(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetSceneFogColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneFogColor(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_frame_SetSceneFogColor(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetSceneFogMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneFogMode(IDirect3DRMFrame2 *This, D3DRMFOGMODE a0) {
  return rm_frame_SetSceneFogMode(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSceneFogParams(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneFogParams(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame2::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetColor(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_frame_SetColor(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetColorRGB(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetColorRGB(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame2::GetZbufferMode. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetZbufferMode(IDirect3DRMFrame2 *This) {
  return rm_frame_GetZbufferMode(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::SetMaterialMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetMaterialMode(IDirect3DRMFrame2 *This, D3DRMMATERIALMODE a0) {
  return rm_frame_SetMaterialMode(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetOrientation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetOrientation(RM_SELF(This, rm_frame, if2), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame2::SetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetPosition(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetPosition(RM_SELF(This, rm_frame, if2), x0, a1, a2, a3);
}

/* IDirect3DRMFrame2::SetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetRotation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetRotation(RM_SELF(This, rm_frame, if2), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::SetSortMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetSortMode(IDirect3DRMFrame2 *This, D3DRMSORTMODE a0) {
  return rm_frame_SetSortMode(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetTexture(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetTexture(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetTextureTopology(IDirect3DRMFrame2 *This, BOOL a0, BOOL a1) {
  return rm_frame_SetTextureTopology(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::SetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetVelocity(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetVelocity(RM_SELF(This, rm_frame, if2), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::SetZbufferMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetZbufferMode(IDirect3DRMFrame2 *This, D3DRMZBUFFERMODE a0) {
  return rm_frame_SetZbufferMode(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::Transform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_Transform(IDirect3DRMFrame2 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_Transform(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::AddMoveCallback2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_AddMoveCallback2(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1, DWORD a2) {
  return rm_frame_AddMoveCallback2(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame2::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  return rm_frame_GetBox(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::GetBoxEnable. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetBoxEnable(IDirect3DRMFrame2 *This) {
  return rm_frame_GetBoxEnable(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetAxes(IDirect3DRMFrame2 *This, LPD3DVECTOR a0, LPD3DVECTOR a1) {
  return rm_frame_GetAxes(RM_SELF(This, rm_frame, if2), a0, a1);
}

/* IDirect3DRMFrame2::GetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetMaterial(IDirect3DRMFrame2 *This, LPDIRECT3DRMMATERIAL FAR * a0) {
  rm_mat *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetMaterial(RM_SELF(This, rm_frame, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFrame2::GetInheritAxes. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetInheritAxes(IDirect3DRMFrame2 *This) {
  return rm_frame_GetInheritAxes(RM_SELF(This, rm_frame, if2));
}

/* IDirect3DRMFrame2::GetHierarchyBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_GetHierarchyBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  return rm_frame_GetHierarchyBox(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  return rm_frame_SetBox(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetBoxEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetBoxEnable(IDirect3DRMFrame2 *This, BOOL a0) {
  return rm_frame_SetBoxEnable(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetAxes(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5) {
  return rm_frame_SetAxes(RM_SELF(This, rm_frame, if2), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMFrame2::SetInheritAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetInheritAxes(IDirect3DRMFrame2 *This, BOOL a0) {
  return rm_frame_SetInheritAxes(RM_SELF(This, rm_frame, if2), a0);
}

/* IDirect3DRMFrame2::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetMaterial(IDirect3DRMFrame2 *This, LPDIRECT3DRMMATERIAL a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetMaterial(RM_SELF(This, rm_frame, if2), x0);
}

/* IDirect3DRMFrame2::SetQuaternion. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_SetQuaternion(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DRMQUATERNION FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetQuaternion(RM_SELF(This, rm_frame, if2), x0, a1);
}

/* IDirect3DRMFrame2::RayPick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_RayPick(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DRMRAY a1, DWORD a2, LPDIRECT3DRMPICKED2ARRAY FAR * a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_array *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_RayPick(RM_SELF(This, rm_frame, if2), x0, a1, a2, &x3);
  *a3 = (LPDIRECT3DRMPICKED2ARRAY)(x3 ? (void *)&x3->iface : NULL);
  return r;
}

/* IDirect3DRMFrame2::Save. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame2_Save(IDirect3DRMFrame2 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  return rm_frame_Save(RM_SELF(This, rm_frame, if2), a0, a1, a2);
}

/* IDirect3DRMFrame3::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_QueryInterface(IDirect3DRMFrame3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddRef(IDirect3DRMFrame3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_frame, if3)->hdr);
}

/* IDirect3DRMFrame3::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFrame3_Release(IDirect3DRMFrame3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_frame, if3)->hdr);
}

/* IDirect3DRMFrame3::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_Clone(IDirect3DRMFrame3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame3::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddDestroyCallback(IDirect3DRMFrame3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_DeleteDestroyCallback(IDirect3DRMFrame3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetAppData(IDirect3DRMFrame3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_frame, if3)->hdr, a0);
}

/* IDirect3DRMFrame3::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetAppData(IDirect3DRMFrame3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_frame, if3)->hdr);
}

/* IDirect3DRMFrame3::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetName(IDirect3DRMFrame3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_frame, if3)->hdr, a0);
}

/* IDirect3DRMFrame3::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetName(IDirect3DRMFrame3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetClassName(IDirect3DRMFrame3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_frame, if3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::AddChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddChild(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddChild(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::AddLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddLight(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddLight(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::AddMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddMoveCallback(IDirect3DRMFrame3 *This, D3DRMFRAME3MOVECALLBACK a0, LPVOID a1, DWORD a2) {
  return rm_frame_AddMoveCallback3(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::AddTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddTransform(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  return rm_frame_AddTransform(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::AddTranslation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddTranslation(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddTranslation(RM_SELF(This, rm_frame, if3), a0, a1, a2, a3);
}

/* IDirect3DRMFrame3::AddScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddScale(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_frame_AddScale(RM_SELF(This, rm_frame, if3), a0, a1, a2, a3);
}

/* IDirect3DRMFrame3::AddRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddRotation(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  return rm_frame_AddRotation(RM_SELF(This, rm_frame, if3), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::AddVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_AddVisual(IDirect3DRMFrame3 *This, LPUNKNOWN a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_AddVisual(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::GetChildren. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetChildren(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetChildren(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = (LPDIRECT3DRMFRAMEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame3::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetColor(IDirect3DRMFrame3 *This) {
  return rm_frame_GetColor(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetLights. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetLights(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetLights(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = (LPDIRECT3DRMLIGHTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMFrame3::GetMaterialMode. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetMaterialMode(IDirect3DRMFrame3 *This) {
  return rm_frame_GetMaterialMode(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetParent. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetParent(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetParent(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMFrame3::GetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetPosition(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetPosition(RM_SELF(This, rm_frame, if3), x0, a1);
}

/* IDirect3DRMFrame3::GetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetRotation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetRotation(RM_SELF(This, rm_frame, if3), x0, a1, a2);
}

/* IDirect3DRMFrame3::GetScene. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetScene(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetScene(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMFrame3::GetSortMode. */
static D3DRMSORTMODE STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSortMode(IDirect3DRMFrame3 *This) {
  return rm_frame_GetSortMode(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetTexture(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 FAR * a0) {
  rm_tex *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetTexture(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMFrame3::GetTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetTransform(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DRMMATRIX4D a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetTransform3(RM_SELF(This, rm_frame, if3), x0, a1);
}

/* IDirect3DRMFrame3::GetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetVelocity(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, BOOL a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetVelocity(RM_SELF(This, rm_frame, if3), x0, a1, a2);
}

/* IDirect3DRMFrame3::GetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetOrientation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_GetOrientation(RM_SELF(This, rm_frame, if3), x0, a1, a2);
}

/* IDirect3DRMFrame3::GetVisuals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetVisuals(IDirect3DRMFrame3 *This, LPDWORD a0, LPUNKNOWN FAR * a1) {
  return rm_frame_GetVisuals3(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::InverseTransform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_InverseTransform(IDirect3DRMFrame3 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_InverseTransform(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_Load(IDirect3DRMFrame3 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURE3CALLBACK a3, LPVOID a4) {
  return rm_frame_Load3(RM_SELF(This, rm_frame, if3), a0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::LookAt. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_LookAt(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPDIRECT3DRMFRAME3 a1, D3DRMFRAMECONSTRAINT a2) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_frame_LookAt(RM_SELF(This, rm_frame, if3), x0, x1, a2);
}

/* IDirect3DRMFrame3::Move. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_Move(IDirect3DRMFrame3 *This, D3DVALUE a0) {
  return rm_frame_Move(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::DeleteChild. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_DeleteChild(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteChild(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::DeleteLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_DeleteLight(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHT a0) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteLight(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::DeleteMoveCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_DeleteMoveCallback(IDirect3DRMFrame3 *This, D3DRMFRAME3MOVECALLBACK a0, LPVOID a1) {
  return rm_frame_DeleteMoveCallback3(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::DeleteVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_DeleteVisual(IDirect3DRMFrame3 *This, LPUNKNOWN a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_DeleteVisual(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::GetSceneBackground. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneBackground(IDirect3DRMFrame3 *This) {
  return rm_frame_GetSceneBackground(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneBackgroundDepth(IDirect3DRMFrame3 *This, LPDIRECTDRAWSURFACE FAR * a0) {
  return rm_frame_GetSceneBackgroundDepth(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::GetSceneFogColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneFogColor(IDirect3DRMFrame3 *This) {
  return rm_frame_GetSceneFogColor(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetSceneFogEnable. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneFogEnable(IDirect3DRMFrame3 *This) {
  return rm_frame_GetSceneFogEnable(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetSceneFogMode. */
static D3DRMFOGMODE STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneFogMode(IDirect3DRMFrame3 *This) {
  return rm_frame_GetSceneFogMode(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneFogParams(IDirect3DRMFrame3 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_frame_GetSceneFogParams(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::SetSceneBackground. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneBackground(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_frame_SetSceneBackground(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneBackgroundRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneBackgroundRGB(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneBackgroundRGB(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::SetSceneBackgroundDepth. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneBackgroundDepth(IDirect3DRMFrame3 *This, LPDIRECTDRAWSURFACE a0) {
  return rm_frame_SetSceneBackgroundDepth(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneBackgroundImage. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneBackgroundImage(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetSceneBackgroundImage(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::SetSceneFogEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneFogEnable(IDirect3DRMFrame3 *This, BOOL a0) {
  return rm_frame_SetSceneFogEnable(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneFogColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneFogColor(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_frame_SetSceneFogColor(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneFogMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneFogMode(IDirect3DRMFrame3 *This, D3DRMFOGMODE a0) {
  return rm_frame_SetSceneFogMode(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneFogParams. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneFogParams(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetSceneFogParams(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetColor(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_frame_SetColor(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetColorRGB(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_frame_SetColorRGB(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::GetZbufferMode. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetZbufferMode(IDirect3DRMFrame3 *This) {
  return rm_frame_GetZbufferMode(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::SetMaterialMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetMaterialMode(IDirect3DRMFrame3 *This, D3DRMMATERIALMODE a0) {
  return rm_frame_SetMaterialMode(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetOrientation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetOrientation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetOrientation(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame3::SetPosition. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetPosition(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetPosition(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3);
}

/* IDirect3DRMFrame3::SetRotation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetRotation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetRotation(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::SetSortMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSortMode(IDirect3DRMFrame3 *This, D3DRMSORTMODE a0) {
  return rm_frame_SetSortMode(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetTexture(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetTexture(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::SetVelocity. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetVelocity(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetVelocity(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::SetZbufferMode. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetZbufferMode(IDirect3DRMFrame3 *This, D3DRMZBUFFERMODE a0) {
  return rm_frame_SetZbufferMode(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::Transform. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_Transform(IDirect3DRMFrame3 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  return rm_frame_Transform(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  return rm_frame_GetBox(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::GetBoxEnable. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetBoxEnable(IDirect3DRMFrame3 *This) {
  return rm_frame_GetBoxEnable(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetAxes(IDirect3DRMFrame3 *This, LPD3DVECTOR a0, LPD3DVECTOR a1) {
  return rm_frame_GetAxes(RM_SELF(This, rm_frame, if3), a0, a1);
}

/* IDirect3DRMFrame3::GetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetMaterial(IDirect3DRMFrame3 *This, LPDIRECT3DRMMATERIAL2 FAR * a0) {
  rm_mat *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_GetMaterial(RM_SELF(This, rm_frame, if3), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRMFrame3::GetInheritAxes. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetInheritAxes(IDirect3DRMFrame3 *This) {
  return rm_frame_GetInheritAxes(RM_SELF(This, rm_frame, if3));
}

/* IDirect3DRMFrame3::GetHierarchyBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetHierarchyBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  return rm_frame_GetHierarchyBox(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  return rm_frame_SetBox(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetBoxEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetBoxEnable(IDirect3DRMFrame3 *This, BOOL a0) {
  return rm_frame_SetBoxEnable(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetAxes(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5) {
  return rm_frame_SetAxes(RM_SELF(This, rm_frame, if3), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMFrame3::SetInheritAxes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetInheritAxes(IDirect3DRMFrame3 *This, BOOL a0) {
  return rm_frame_SetInheritAxes(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetMaterial(IDirect3DRMFrame3 *This, LPDIRECT3DRMMATERIAL2 a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetMaterial(RM_SELF(This, rm_frame, if3), x0);
}

/* IDirect3DRMFrame3::SetQuaternion. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetQuaternion(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DRMQUATERNION FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_SetQuaternion(RM_SELF(This, rm_frame, if3), x0, a1);
}

/* IDirect3DRMFrame3::RayPick. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_RayPick(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DRMRAY a1, DWORD a2, LPDIRECT3DRMPICKED2ARRAY FAR * a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_array *x3 = NULL;
  if (!a3)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_frame_RayPick(RM_SELF(This, rm_frame, if3), x0, a1, a2, &x3);
  *a3 = (LPDIRECT3DRMPICKED2ARRAY)(x3 ? (void *)&x3->iface : NULL);
  return r;
}

/* IDirect3DRMFrame3::Save. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_Save(IDirect3DRMFrame3 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  return rm_frame_Save(RM_SELF(This, rm_frame, if3), a0, a1, a2);
}

/* IDirect3DRMFrame3::TransformVectors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_TransformVectors(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, DWORD a1, LPD3DVECTOR a2, LPD3DVECTOR a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_TransformVectors(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3);
}

/* IDirect3DRMFrame3::InverseTransformVectors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_InverseTransformVectors(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, DWORD a1, LPD3DVECTOR a2, LPD3DVECTOR a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_frame_InverseTransformVectors(RM_SELF(This, rm_frame, if3), x0, a1, a2, a3);
}

/* IDirect3DRMFrame3::SetTraversalOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetTraversalOptions(IDirect3DRMFrame3 *This, DWORD a0) {
  return rm_frame_SetTraversalOptions(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::GetTraversalOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetTraversalOptions(IDirect3DRMFrame3 *This, LPDWORD a0) {
  return rm_frame_GetTraversalOptions(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetSceneFogMethod. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetSceneFogMethod(IDirect3DRMFrame3 *This, DWORD a0) {
  return rm_frame_SetSceneFogMethod(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::GetSceneFogMethod. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetSceneFogMethod(IDirect3DRMFrame3 *This, LPDWORD a0) {
  return rm_frame_GetSceneFogMethod(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::SetMaterialOverride. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_SetMaterialOverride(IDirect3DRMFrame3 *This, LPD3DRMMATERIALOVERRIDE a0) {
  return rm_frame_SetMaterialOverride(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMFrame3::GetMaterialOverride. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFrame3_GetMaterialOverride(IDirect3DRMFrame3 *This, LPD3DRMMATERIALOVERRIDE a0) {
  return rm_frame_GetMaterialOverride(RM_SELF(This, rm_frame, if3), a0);
}

/* IDirect3DRMMesh::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_QueryInterface(IDirect3DRMMesh *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMesh_AddRef(IDirect3DRMMesh *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mesh, if1)->hdr);
}

/* IDirect3DRMMesh::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMesh_Release(IDirect3DRMMesh *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mesh, if1)->hdr);
}

/* IDirect3DRMMesh::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_Clone(IDirect3DRMMesh *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMMesh::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_AddDestroyCallback(IDirect3DRMMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_DeleteDestroyCallback(IDirect3DRMMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetAppData(IDirect3DRMMesh *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mesh, if1)->hdr, a0);
}

/* IDirect3DRMMesh::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMesh_GetAppData(IDirect3DRMMesh *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mesh, if1)->hdr);
}

/* IDirect3DRMMesh::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetName(IDirect3DRMMesh *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mesh, if1)->hdr, a0);
}

/* IDirect3DRMMesh::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetName(IDirect3DRMMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetClassName(IDirect3DRMMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::Scale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_Scale(IDirect3DRMMesh *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mesh_Scale(RM_SELF(This, rm_mesh, if1), a0, a1, a2);
}

/* IDirect3DRMMesh::Translate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_Translate(IDirect3DRMMesh *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mesh_Translate(RM_SELF(This, rm_mesh, if1), a0, a1, a2);
}

/* IDirect3DRMMesh::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetBox(IDirect3DRMMesh *This, LPD3DRMBOX a0) {
  return rm_mesh_GetBox(RM_SELF(This, rm_mesh, if1), a0);
}

/* IDirect3DRMMesh::AddGroup. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_AddGroup(IDirect3DRMMesh *This, unsigned a0, unsigned a1, unsigned a2, unsigned FAR * a3, D3DRMGROUPINDEX FAR * a4) {
  return rm_mesh_AddGroup(RM_SELF(This, rm_mesh, if1), a0, a1, a2, a3, a4);
}

/* IDirect3DRMMesh::SetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetVertices(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, unsigned a1, unsigned a2, D3DRMVERTEX FAR * a3) {
  return rm_mesh_SetVertices(RM_SELF(This, rm_mesh, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMesh::SetGroupColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupColor(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DCOLOR a1) {
  return rm_mesh_SetGroupColor(RM_SELF(This, rm_mesh, if1), a0, a1);
}

/* IDirect3DRMMesh::SetGroupColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupColorRGB(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mesh_SetGroupColorRGB(RM_SELF(This, rm_mesh, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMesh::SetGroupMapping. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupMapping(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DRMMAPPING a1) {
  return rm_mesh_SetGroupMapping(RM_SELF(This, rm_mesh, if1), a0, a1);
}

/* IDirect3DRMMesh::SetGroupQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupQuality(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DRMRENDERQUALITY a1) {
  return rm_mesh_SetGroupQuality(RM_SELF(This, rm_mesh, if1), a0, a1);
}

/* IDirect3DRMMesh::SetGroupMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupMaterial(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMMATERIAL a1) {
  rm_mat *x1 = (rm_mat *)rm_from(a1, RM_KIND_MAT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_mesh_SetGroupMaterial(RM_SELF(This, rm_mesh, if1), a0, x1);
}

/* IDirect3DRMMesh::SetGroupTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_SetGroupTexture(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMTEXTURE a1) {
  rm_tex *x1 = (rm_tex *)rm_from(a1, RM_KIND_TEX);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_mesh_SetGroupTexture(RM_SELF(This, rm_mesh, if1), a0, x1);
}

/* IDirect3DRMMesh::GetGroupCount. */
static unsigned STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupCount(IDirect3DRMMesh *This) {
  return rm_mesh_GetGroupCount(RM_SELF(This, rm_mesh, if1));
}

/* IDirect3DRMMesh::GetGroup. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroup(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, unsigned FAR * a1, unsigned FAR * a2, unsigned FAR * a3, DWORD FAR * a4, unsigned FAR * a5) {
  return rm_mesh_GetGroup(RM_SELF(This, rm_mesh, if1), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMMesh::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetVertices(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, DWORD a1, DWORD a2, D3DRMVERTEX FAR * a3) {
  return rm_mesh_GetVertices(RM_SELF(This, rm_mesh, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMesh::GetGroupColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupColor(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  return rm_mesh_GetGroupColor(RM_SELF(This, rm_mesh, if1), a0);
}

/* IDirect3DRMMesh::GetGroupMapping. */
static D3DRMMAPPING STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupMapping(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  return rm_mesh_GetGroupMapping(RM_SELF(This, rm_mesh, if1), a0);
}

/* IDirect3DRMMesh::GetGroupQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupQuality(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  return rm_mesh_GetGroupQuality(RM_SELF(This, rm_mesh, if1), a0);
}

/* IDirect3DRMMesh::GetGroupMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupMaterial(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMMATERIAL FAR * a1) {
  rm_mat *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mesh_GetGroupMaterial(RM_SELF(This, rm_mesh, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRMMesh::GetGroupTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMesh_GetGroupTexture(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  rm_tex *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mesh_GetGroupTexture(RM_SELF(This, rm_mesh, if1), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_QueryInterface(IDirect3DRMMeshBuilder *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddRef(IDirect3DRMMeshBuilder *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mb, if1)->hdr);
}

/* IDirect3DRMMeshBuilder::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Release(IDirect3DRMMeshBuilder *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mb, if1)->hdr);
}

/* IDirect3DRMMeshBuilder::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Clone(IDirect3DRMMeshBuilder *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddDestroyCallback(IDirect3DRMMeshBuilder *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_DeleteDestroyCallback(IDirect3DRMMeshBuilder *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetAppData(IDirect3DRMMeshBuilder *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mb, if1)->hdr, a0);
}

/* IDirect3DRMMeshBuilder::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetAppData(IDirect3DRMMeshBuilder *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mb, if1)->hdr);
}

/* IDirect3DRMMeshBuilder::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetName(IDirect3DRMMeshBuilder *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mb, if1)->hdr, a0);
}

/* IDirect3DRMMeshBuilder::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetName(IDirect3DRMMeshBuilder *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetClassName(IDirect3DRMMeshBuilder *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mb, if1)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Load(IDirect3DRMMeshBuilder *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  return rm_mb_Load(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3, a4);
}

/* IDirect3DRMMeshBuilder::Save. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Save(IDirect3DRMMeshBuilder *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  return rm_mb_Save(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::Scale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Scale(IDirect3DRMMeshBuilder *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Scale(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::Translate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_Translate(IDirect3DRMMeshBuilder *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Translate(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::SetColorSource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetColorSource(IDirect3DRMMeshBuilder *This, D3DRMCOLORSOURCE a0) {
  return rm_mb_SetColorSource(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetBox(IDirect3DRMMeshBuilder *This, LPD3DRMBOX a0) {
  return rm_mb_GetBox(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::GenerateNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GenerateNormals(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GenerateNormals(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::GetColorSource. */
static D3DRMCOLORSOURCE STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetColorSource(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GetColorSource(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::AddMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddMesh(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMMESH a0) {
  rm_mesh *x0 = (rm_mesh *)rm_from(a0, RM_KIND_MESH);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMesh(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::AddMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddMeshBuilder(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMMESHBUILDER a0) {
  rm_mb *x0 = (rm_mb *)rm_from(a0, RM_KIND_MB);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMeshBuilder(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::AddFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddFrame(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFrame(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::AddFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddFace(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMFACE a0) {
  rm_face *x0 = (rm_face *)rm_from(a0, RM_KIND_FACE);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFace(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::AddFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddFaces(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVECTOR FAR * a1, DWORD a2, D3DVECTOR FAR * a3, DWORD FAR * a4, LPDIRECT3DRMFACEARRAY FAR * a5) {
  rm_array *x5 = NULL;
  HRESULT r = rm_mb_AddFaces(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3, a4, a5 ? &x5 : NULL);
  if (a5)
    *a5 = (LPDIRECT3DRMFACEARRAY)(x5 ? (void *)&x5->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder::ReserveSpace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_ReserveSpace(IDirect3DRMMeshBuilder *This, DWORD a0, DWORD a1, DWORD a2) {
  return rm_mb_ReserveSpace(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetColorRGB(IDirect3DRMMeshBuilder *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetColorRGB(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetColor(IDirect3DRMMeshBuilder *This, D3DCOLOR a0) {
  return rm_mb_SetColor(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetTexture(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetTexture(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetMaterial(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMMATERIAL a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetMaterial(RM_SELF(This, rm_mb, if1), x0);
}

/* IDirect3DRMMeshBuilder::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetTextureTopology(IDirect3DRMMeshBuilder *This, BOOL a0, BOOL a1) {
  return rm_mb_SetTextureTopology(RM_SELF(This, rm_mb, if1), a0, a1);
}

/* IDirect3DRMMeshBuilder::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetQuality(IDirect3DRMMeshBuilder *This, D3DRMRENDERQUALITY a0) {
  return rm_mb_SetQuality(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::SetPerspective. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetPerspective(IDirect3DRMMeshBuilder *This, BOOL a0) {
  return rm_mb_SetPerspective(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::SetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetVertex(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertex(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder::SetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetNormal(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetNormal(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder::SetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetTextureCoordinates(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetTextureCoordinates(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::SetVertexColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetVertexColor(IDirect3DRMMeshBuilder *This, DWORD a0, D3DCOLOR a1) {
  return rm_mb_SetVertexColor(RM_SELF(This, rm_mb, if1), a0, a1);
}

/* IDirect3DRMMeshBuilder::SetVertexColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_SetVertexColorRGB(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertexColorRGB(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder::GetFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetFaces(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMFACEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_GetFaces(RM_SELF(This, rm_mb, if1), &x0);
  *a0 = (LPDIRECT3DRMFACEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetVertices(IDirect3DRMMeshBuilder *This, DWORD FAR * a0, D3DVECTOR FAR * a1, DWORD FAR * a2, D3DVECTOR FAR * a3, DWORD FAR * a4, DWORD FAR * a5) {
  return rm_mb_GetVertices(RM_SELF(This, rm_mb, if1), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMMeshBuilder::GetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetTextureCoordinates(IDirect3DRMMeshBuilder *This, DWORD a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mb_GetTextureCoordinates(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::AddVertex. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddVertex(IDirect3DRMMeshBuilder *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddVertex(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::AddNormal. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_AddNormal(IDirect3DRMMeshBuilder *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddNormal(RM_SELF(This, rm_mb, if1), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_CreateFace(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMFACE FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateFace(RM_SELF(This, rm_mb, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetQuality(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GetQuality(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::GetPerspective. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetPerspective(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GetPerspective(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::GetFaceCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetFaceCount(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GetFaceCount(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::GetVertexCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetVertexCount(IDirect3DRMMeshBuilder *This) {
  return rm_mb_GetVertexCount(RM_SELF(This, rm_mb, if1));
}

/* IDirect3DRMMeshBuilder::GetVertexColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_GetVertexColor(IDirect3DRMMeshBuilder *This, DWORD a0) {
  return rm_mb_GetVertexColor(RM_SELF(This, rm_mb, if1), a0);
}

/* IDirect3DRMMeshBuilder::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder_CreateMesh(IDirect3DRMMeshBuilder *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateMesh(RM_SELF(This, rm_mb, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_QueryInterface(IDirect3DRMMeshBuilder2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddRef(IDirect3DRMMeshBuilder2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mb, if2)->hdr);
}

/* IDirect3DRMMeshBuilder2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Release(IDirect3DRMMeshBuilder2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mb, if2)->hdr);
}

/* IDirect3DRMMeshBuilder2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Clone(IDirect3DRMMeshBuilder2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddDestroyCallback(IDirect3DRMMeshBuilder2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_DeleteDestroyCallback(IDirect3DRMMeshBuilder2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetAppData(IDirect3DRMMeshBuilder2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mb, if2)->hdr, a0);
}

/* IDirect3DRMMeshBuilder2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetAppData(IDirect3DRMMeshBuilder2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mb, if2)->hdr);
}

/* IDirect3DRMMeshBuilder2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetName(IDirect3DRMMeshBuilder2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mb, if2)->hdr, a0);
}

/* IDirect3DRMMeshBuilder2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetName(IDirect3DRMMeshBuilder2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetClassName(IDirect3DRMMeshBuilder2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mb, if2)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder2::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Load(IDirect3DRMMeshBuilder2 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  return rm_mb_Load(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3, a4);
}

/* IDirect3DRMMeshBuilder2::Save. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Save(IDirect3DRMMeshBuilder2 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  return rm_mb_Save(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::Scale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Scale(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Scale(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::Translate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_Translate(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Translate(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::SetColorSource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetColorSource(IDirect3DRMMeshBuilder2 *This, D3DRMCOLORSOURCE a0) {
  return rm_mb_SetColorSource(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetBox(IDirect3DRMMeshBuilder2 *This, LPD3DRMBOX a0) {
  return rm_mb_GetBox(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::GenerateNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GenerateNormals(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GenerateNormals(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::GetColorSource. */
static D3DRMCOLORSOURCE STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetColorSource(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GetColorSource(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::AddMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddMesh(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMMESH a0) {
  rm_mesh *x0 = (rm_mesh *)rm_from(a0, RM_KIND_MESH);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMesh(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::AddMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddMeshBuilder(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMMESHBUILDER a0) {
  rm_mb *x0 = (rm_mb *)rm_from(a0, RM_KIND_MB);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMeshBuilder(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::AddFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddFrame(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFrame(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::AddFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddFace(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMFACE a0) {
  rm_face *x0 = (rm_face *)rm_from(a0, RM_KIND_FACE);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFace(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::AddFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddFaces(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVECTOR FAR * a1, DWORD a2, D3DVECTOR FAR * a3, DWORD FAR * a4, LPDIRECT3DRMFACEARRAY FAR * a5) {
  rm_array *x5 = NULL;
  HRESULT r = rm_mb_AddFaces(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3, a4, a5 ? &x5 : NULL);
  if (a5)
    *a5 = (LPDIRECT3DRMFACEARRAY)(x5 ? (void *)&x5->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder2::ReserveSpace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_ReserveSpace(IDirect3DRMMeshBuilder2 *This, DWORD a0, DWORD a1, DWORD a2) {
  return rm_mb_ReserveSpace(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetColorRGB(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetColorRGB(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetColor(IDirect3DRMMeshBuilder2 *This, D3DCOLOR a0) {
  return rm_mb_SetColor(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetTexture(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetTexture(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetMaterial(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMMATERIAL a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetMaterial(RM_SELF(This, rm_mb, if2), x0);
}

/* IDirect3DRMMeshBuilder2::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetTextureTopology(IDirect3DRMMeshBuilder2 *This, BOOL a0, BOOL a1) {
  return rm_mb_SetTextureTopology(RM_SELF(This, rm_mb, if2), a0, a1);
}

/* IDirect3DRMMeshBuilder2::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetQuality(IDirect3DRMMeshBuilder2 *This, D3DRMRENDERQUALITY a0) {
  return rm_mb_SetQuality(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::SetPerspective. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetPerspective(IDirect3DRMMeshBuilder2 *This, BOOL a0) {
  return rm_mb_SetPerspective(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::SetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetVertex(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertex(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder2::SetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetNormal(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetNormal(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder2::SetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetTextureCoordinates(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetTextureCoordinates(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::SetVertexColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetVertexColor(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DCOLOR a1) {
  return rm_mb_SetVertexColor(RM_SELF(This, rm_mb, if2), a0, a1);
}

/* IDirect3DRMMeshBuilder2::SetVertexColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_SetVertexColorRGB(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertexColorRGB(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder2::GetFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetFaces(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMFACEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_GetFaces(RM_SELF(This, rm_mb, if2), &x0);
  *a0 = (LPDIRECT3DRMFACEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder2::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetVertices(IDirect3DRMMeshBuilder2 *This, DWORD FAR * a0, D3DVECTOR FAR * a1, DWORD FAR * a2, D3DVECTOR FAR * a3, DWORD FAR * a4, DWORD FAR * a5) {
  return rm_mb_GetVertices(RM_SELF(This, rm_mb, if2), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMMeshBuilder2::GetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetTextureCoordinates(IDirect3DRMMeshBuilder2 *This, DWORD a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mb_GetTextureCoordinates(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::AddVertex. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddVertex(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddVertex(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::AddNormal. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_AddNormal(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddNormal(RM_SELF(This, rm_mb, if2), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder2::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_CreateFace(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMFACE FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateFace(RM_SELF(This, rm_mb, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder2::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetQuality(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GetQuality(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::GetPerspective. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetPerspective(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GetPerspective(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::GetFaceCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetFaceCount(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GetFaceCount(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::GetVertexCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetVertexCount(IDirect3DRMMeshBuilder2 *This) {
  return rm_mb_GetVertexCount(RM_SELF(This, rm_mb, if2));
}

/* IDirect3DRMMeshBuilder2::GetVertexColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetVertexColor(IDirect3DRMMeshBuilder2 *This, DWORD a0) {
  return rm_mb_GetVertexColor(RM_SELF(This, rm_mb, if2), a0);
}

/* IDirect3DRMMeshBuilder2::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_CreateMesh(IDirect3DRMMeshBuilder2 *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateMesh(RM_SELF(This, rm_mb, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder2::GenerateNormals2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GenerateNormals2(IDirect3DRMMeshBuilder2 *This, D3DVALUE a0, DWORD a1) {
  return rm_mb_GenerateNormals2(RM_SELF(This, rm_mb, if2), a0, a1);
}

/* IDirect3DRMMeshBuilder2::GetFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder2_GetFace(IDirect3DRMMeshBuilder2 *This, DWORD a0, LPDIRECT3DRMFACE FAR * a1) {
  rm_face *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_GetFace(RM_SELF(This, rm_mb, if2), a0, &x1);
  *a1 = x1 ? &x1->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder3::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_QueryInterface(IDirect3DRMMeshBuilder3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder3::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddRef(IDirect3DRMMeshBuilder3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mb, if3)->hdr);
}

/* IDirect3DRMMeshBuilder3::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Release(IDirect3DRMMeshBuilder3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mb, if3)->hdr);
}

/* IDirect3DRMMeshBuilder3::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Clone(IDirect3DRMMeshBuilder3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddDestroyCallback(IDirect3DRMMeshBuilder3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder3::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_DeleteDestroyCallback(IDirect3DRMMeshBuilder3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder3::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetAppData(IDirect3DRMMeshBuilder3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mb, if3)->hdr, a0);
}

/* IDirect3DRMMeshBuilder3::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetAppData(IDirect3DRMMeshBuilder3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mb, if3)->hdr);
}

/* IDirect3DRMMeshBuilder3::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetName(IDirect3DRMMeshBuilder3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mb, if3)->hdr, a0);
}

/* IDirect3DRMMeshBuilder3::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetName(IDirect3DRMMeshBuilder3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder3::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetClassName(IDirect3DRMMeshBuilder3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mb, if3)->hdr, a0, a1);
}

/* IDirect3DRMMeshBuilder3::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Load(IDirect3DRMMeshBuilder3 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURE3CALLBACK a3, LPVOID a4) {
  return rm_mb_Load3(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3, a4);
}

/* IDirect3DRMMeshBuilder3::Save. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Save(IDirect3DRMMeshBuilder3 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  return rm_mb_Save(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::Scale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Scale(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Scale(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::Translate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Translate(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_Translate(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::SetColorSource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetColorSource(IDirect3DRMMeshBuilder3 *This, D3DRMCOLORSOURCE a0) {
  return rm_mb_SetColorSource(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetBox(IDirect3DRMMeshBuilder3 *This, LPD3DRMBOX a0) {
  return rm_mb_GetBox(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::GenerateNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GenerateNormals(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, DWORD a1) {
  return rm_mb_GenerateNormals2(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::GetColorSource. */
static D3DRMCOLORSOURCE STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetColorSource(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetColorSource(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMMeshBuilder3::AddMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddMesh(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMMESH a0) {
  rm_mesh *x0 = (rm_mesh *)rm_from(a0, RM_KIND_MESH);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMesh(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::AddMeshBuilder. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddMeshBuilder(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMMESHBUILDER3 a0, DWORD a1) {
  rm_mb *x0 = (rm_mb *)rm_from(a0, RM_KIND_MB);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddMeshBuilder3(RM_SELF(This, rm_mb, if3), x0, a1);
}

/* IDirect3DRMMeshBuilder3::AddFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddFrame(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFrame(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::AddFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddFace(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMFACE2 a0) {
  rm_face *x0 = (rm_face *)rm_from(a0, RM_KIND_FACE);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_AddFace(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::AddFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddFaces(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVECTOR FAR * a1, DWORD a2, D3DVECTOR FAR * a3, DWORD FAR * a4, LPDIRECT3DRMFACEARRAY FAR * a5) {
  rm_array *x5 = NULL;
  HRESULT r = rm_mb_AddFaces(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3, a4, a5 ? &x5 : NULL);
  if (a5)
    *a5 = (LPDIRECT3DRMFACEARRAY)(x5 ? (void *)&x5->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder3::ReserveSpace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_ReserveSpace(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1, DWORD a2) {
  return rm_mb_ReserveSpace(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetColorRGB(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetColorRGB(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetColor(IDirect3DRMMeshBuilder3 *This, D3DCOLOR a0) {
  return rm_mb_SetColor(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetTexture(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMTEXTURE3 a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetTexture(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetMaterial(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMMATERIAL2 a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_SetMaterial(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetTextureTopology(IDirect3DRMMeshBuilder3 *This, BOOL a0, BOOL a1) {
  return rm_mb_SetTextureTopology(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetQuality(IDirect3DRMMeshBuilder3 *This, D3DRMRENDERQUALITY a0) {
  return rm_mb_SetQuality(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::SetPerspective. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetPerspective(IDirect3DRMMeshBuilder3 *This, BOOL a0) {
  return rm_mb_SetPerspective(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::SetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetVertex(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertex(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder3::SetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetNormal(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetNormal(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder3::SetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetTextureCoordinates(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_SetTextureCoordinates(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::SetVertexColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetVertexColor(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DCOLOR a1) {
  return rm_mb_SetVertexColor(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::SetVertexColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetVertexColorRGB(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_mb_SetVertexColorRGB(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder3::GetFaces. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetFaces(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMFACEARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_GetFaces(RM_SELF(This, rm_mb, if3), &x0);
  *a0 = (LPDIRECT3DRMFACEARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMMeshBuilder3::GetGeometry. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetGeometry(IDirect3DRMMeshBuilder3 *This, DWORD FAR * a0, D3DVECTOR FAR * a1, DWORD FAR * a2, D3DVECTOR FAR * a3, DWORD FAR * a4, DWORD FAR * a5) {
  return rm_mb_GetGeometry(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMMeshBuilder3::GetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetTextureCoordinates(IDirect3DRMMeshBuilder3 *This, DWORD a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mb_GetTextureCoordinates(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::AddVertex. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddVertex(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddVertex(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::AddNormal. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddNormal(IDirect3DRMMeshBuilder3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mb_AddNormal(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::CreateFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_CreateFace(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMFACE2 FAR * a0) {
  rm_face *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateFace(RM_SELF(This, rm_mb, if3), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder3::GetQuality. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetQuality(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetQuality(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMMeshBuilder3::GetPerspective. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetPerspective(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetPerspective(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMMeshBuilder3::GetFaceCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetFaceCount(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetFaceCount(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMMeshBuilder3::GetVertexCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetVertexCount(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetVertexCount(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMMeshBuilder3::GetVertexColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetVertexColor(IDirect3DRMMeshBuilder3 *This, DWORD a0) {
  return rm_mb_GetVertexColor(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_CreateMesh(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_CreateMesh(RM_SELF(This, rm_mb, if3), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder3::GetFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetFace(IDirect3DRMMeshBuilder3 *This, DWORD a0, LPDIRECT3DRMFACE2 FAR * a1) {
  rm_face *x1 = NULL;
  if (!a1)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_mb_GetFace(RM_SELF(This, rm_mb, if3), a0, &x1);
  *a1 = x1 ? &x1->if2 : NULL;
  return r;
}

/* IDirect3DRMMeshBuilder3::GetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetVertex(IDirect3DRMMeshBuilder3 *This, DWORD a0, LPD3DVECTOR a1) {
  return rm_mb_GetVertex(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::GetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetNormal(IDirect3DRMMeshBuilder3 *This, DWORD a0, LPD3DVECTOR a1) {
  return rm_mb_GetNormal(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::DeleteVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_DeleteVertices(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1) {
  return rm_mb_DeleteVertices(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::DeleteNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_DeleteNormals(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1) {
  return rm_mb_DeleteNormals(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::DeleteFace. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_DeleteFace(IDirect3DRMMeshBuilder3 *This, LPDIRECT3DRMFACE2 a0) {
  rm_face *x0 = (rm_face *)rm_from(a0, RM_KIND_FACE);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_mb_DeleteFace(RM_SELF(This, rm_mb, if3), x0);
}

/* IDirect3DRMMeshBuilder3::Empty. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Empty(IDirect3DRMMeshBuilder3 *This, DWORD a0) {
  return rm_mb_Empty(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::Optimize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Optimize(IDirect3DRMMeshBuilder3 *This, DWORD a0) {
  return rm_mb_Optimize(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::AddFacesIndexed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddFacesIndexed(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD FAR * a1, DWORD FAR * a2, DWORD FAR * a3) {
  return rm_mb_AddFacesIndexed(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder3::CreateSubMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_CreateSubMesh(IDirect3DRMMeshBuilder3 *This, LPUNKNOWN FAR * a0) {
  return rm_mb_CreateSubMesh(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::GetParentMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetParentMesh(IDirect3DRMMeshBuilder3 *This, DWORD a0, LPUNKNOWN FAR * a1) {
  return rm_mb_GetParentMesh(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::GetSubMeshes. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetSubMeshes(IDirect3DRMMeshBuilder3 *This, LPDWORD a0, LPUNKNOWN FAR * a1) {
  return rm_mb_GetSubMeshes(RM_SELF(This, rm_mb, if3), a0, a1);
}

/* IDirect3DRMMeshBuilder3::DeleteSubMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_DeleteSubMesh(IDirect3DRMMeshBuilder3 *This, LPUNKNOWN a0) {
  return rm_mb_DeleteSubMesh(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::Enable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_Enable(IDirect3DRMMeshBuilder3 *This, DWORD a0) {
  return rm_mb_Enable(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::GetEnable. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetEnable(IDirect3DRMMeshBuilder3 *This, DWORD FAR * a0) {
  return rm_mb_GetEnable(RM_SELF(This, rm_mb, if3), a0);
}

/* IDirect3DRMMeshBuilder3::AddTriangles. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_AddTriangles(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1, DWORD a2, LPVOID a3) {
  return rm_mb_AddTriangles(RM_SELF(This, rm_mb, if3), a0, a1, a2, a3);
}

/* IDirect3DRMMeshBuilder3::SetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetVertices(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1, LPD3DVECTOR a2) {
  return rm_mb_SetVertices(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetVertices(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD FAR * a1, LPD3DVECTOR a2) {
  return rm_mb_GetVertices3(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::SetNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_SetNormals(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD a1, LPD3DVECTOR a2) {
  return rm_mb_SetNormals(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::GetNormals. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetNormals(IDirect3DRMMeshBuilder3 *This, DWORD a0, DWORD FAR * a1, LPD3DVECTOR a2) {
  return rm_mb_GetNormals(RM_SELF(This, rm_mb, if3), a0, a1, a2);
}

/* IDirect3DRMMeshBuilder3::GetNormalCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMMeshBuilder3_GetNormalCount(IDirect3DRMMeshBuilder3 *This) {
  return rm_mb_GetNormalCount(RM_SELF(This, rm_mb, if3));
}

/* IDirect3DRMFace::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_QueryInterface(IDirect3DRMFace *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_face, if1)->hdr, a0, a1);
}

/* IDirect3DRMFace::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFace_AddRef(IDirect3DRMFace *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_face, if1)->hdr);
}

/* IDirect3DRMFace::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFace_Release(IDirect3DRMFace *This) {
  return rm_obj_Release(&RM_SELF(This, rm_face, if1)->hdr);
}

/* IDirect3DRMFace::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_Clone(IDirect3DRMFace *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_face, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMFace::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_AddDestroyCallback(IDirect3DRMFace *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_face, if1)->hdr, a0, a1);
}

/* IDirect3DRMFace::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_DeleteDestroyCallback(IDirect3DRMFace *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_face, if1)->hdr, a0, a1);
}

/* IDirect3DRMFace::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetAppData(IDirect3DRMFace *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_face, if1)->hdr, a0);
}

/* IDirect3DRMFace::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMFace_GetAppData(IDirect3DRMFace *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_face, if1)->hdr);
}

/* IDirect3DRMFace::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetName(IDirect3DRMFace *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_face, if1)->hdr, a0);
}

/* IDirect3DRMFace::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetName(IDirect3DRMFace *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_face, if1)->hdr, a0, a1);
}

/* IDirect3DRMFace::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetClassName(IDirect3DRMFace *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_face, if1)->hdr, a0, a1);
}

/* IDirect3DRMFace::AddVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_AddVertex(IDirect3DRMFace *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_AddVertex(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::AddVertexAndNormalIndexed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_AddVertexAndNormalIndexed(IDirect3DRMFace *This, DWORD a0, DWORD a1) {
  return rm_face_AddVertexAndNormalIndexed(RM_SELF(This, rm_face, if1), a0, a1);
}

/* IDirect3DRMFace::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetColorRGB(IDirect3DRMFace *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_SetColorRGB(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetColor(IDirect3DRMFace *This, D3DCOLOR a0) {
  return rm_face_SetColor(RM_SELF(This, rm_face, if1), a0);
}

/* IDirect3DRMFace::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetTexture(IDirect3DRMFace *This, LPDIRECT3DRMTEXTURE a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_face_SetTexture(RM_SELF(This, rm_face, if1), x0);
}

/* IDirect3DRMFace::SetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetTextureCoordinates(IDirect3DRMFace *This, DWORD a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_SetTextureCoordinates(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetMaterial(IDirect3DRMFace *This, LPDIRECT3DRMMATERIAL a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_face_SetMaterial(RM_SELF(This, rm_face, if1), x0);
}

/* IDirect3DRMFace::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_SetTextureTopology(IDirect3DRMFace *This, BOOL a0, BOOL a1) {
  return rm_face_SetTextureTopology(RM_SELF(This, rm_face, if1), a0, a1);
}

/* IDirect3DRMFace::GetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetVertex(IDirect3DRMFace *This, DWORD a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  return rm_face_GetVertex(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetVertices(IDirect3DRMFace *This, DWORD FAR * a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  return rm_face_GetVertices(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::GetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetTextureCoordinates(IDirect3DRMFace *This, DWORD a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_face_GetTextureCoordinates(RM_SELF(This, rm_face, if1), a0, a1, a2);
}

/* IDirect3DRMFace::GetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetTextureTopology(IDirect3DRMFace *This, BOOL FAR * a0, BOOL FAR * a1) {
  return rm_face_GetTextureTopology(RM_SELF(This, rm_face, if1), a0, a1);
}

/* IDirect3DRMFace::GetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetNormal(IDirect3DRMFace *This, LPD3DVECTOR a0) {
  return rm_face_GetNormal(RM_SELF(This, rm_face, if1), a0);
}

/* IDirect3DRMFace::GetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetTexture(IDirect3DRMFace *This, LPDIRECT3DRMTEXTURE FAR * a0) {
  rm_tex *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_face_GetTexture(RM_SELF(This, rm_face, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFace::GetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace_GetMaterial(IDirect3DRMFace *This, LPDIRECT3DRMMATERIAL FAR * a0) {
  rm_mat *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_face_GetMaterial(RM_SELF(This, rm_face, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMFace::GetVertexCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace_GetVertexCount(IDirect3DRMFace *This) {
  return rm_face_GetVertexCount(RM_SELF(This, rm_face, if1));
}

/* IDirect3DRMFace::GetVertexIndex. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace_GetVertexIndex(IDirect3DRMFace *This, DWORD a0) {
  return rm_face_GetVertexIndex(RM_SELF(This, rm_face, if1), a0);
}

/* IDirect3DRMFace::GetTextureCoordinateIndex. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace_GetTextureCoordinateIndex(IDirect3DRMFace *This, DWORD a0) {
  return rm_face_GetTextureCoordinateIndex(RM_SELF(This, rm_face, if1), a0);
}

/* IDirect3DRMFace::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFace_GetColor(IDirect3DRMFace *This) {
  return rm_face_GetColor(RM_SELF(This, rm_face, if1));
}

/* IDirect3DRMFace2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_QueryInterface(IDirect3DRMFace2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_face, if2)->hdr, a0, a1);
}

/* IDirect3DRMFace2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFace2_AddRef(IDirect3DRMFace2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_face, if2)->hdr);
}

/* IDirect3DRMFace2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMFace2_Release(IDirect3DRMFace2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_face, if2)->hdr);
}

/* IDirect3DRMFace2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_Clone(IDirect3DRMFace2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_face, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMFace2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_AddDestroyCallback(IDirect3DRMFace2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_face, if2)->hdr, a0, a1);
}

/* IDirect3DRMFace2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_DeleteDestroyCallback(IDirect3DRMFace2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_face, if2)->hdr, a0, a1);
}

/* IDirect3DRMFace2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetAppData(IDirect3DRMFace2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_face, if2)->hdr, a0);
}

/* IDirect3DRMFace2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMFace2_GetAppData(IDirect3DRMFace2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_face, if2)->hdr);
}

/* IDirect3DRMFace2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetName(IDirect3DRMFace2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_face, if2)->hdr, a0);
}

/* IDirect3DRMFace2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetName(IDirect3DRMFace2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_face, if2)->hdr, a0, a1);
}

/* IDirect3DRMFace2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetClassName(IDirect3DRMFace2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_face, if2)->hdr, a0, a1);
}

/* IDirect3DRMFace2::AddVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_AddVertex(IDirect3DRMFace2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_AddVertex(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::AddVertexAndNormalIndexed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_AddVertexAndNormalIndexed(IDirect3DRMFace2 *This, DWORD a0, DWORD a1) {
  return rm_face_AddVertexAndNormalIndexed(RM_SELF(This, rm_face, if2), a0, a1);
}

/* IDirect3DRMFace2::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetColorRGB(IDirect3DRMFace2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_SetColorRGB(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetColor(IDirect3DRMFace2 *This, D3DCOLOR a0) {
  return rm_face_SetColor(RM_SELF(This, rm_face, if2), a0);
}

/* IDirect3DRMFace2::SetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetTexture(IDirect3DRMFace2 *This, LPDIRECT3DRMTEXTURE3 a0) {
  rm_tex *x0 = (rm_tex *)rm_from(a0, RM_KIND_TEX);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_face_SetTexture(RM_SELF(This, rm_face, if2), x0);
}

/* IDirect3DRMFace2::SetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetTextureCoordinates(IDirect3DRMFace2 *This, DWORD a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_face_SetTextureCoordinates(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::SetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetMaterial(IDirect3DRMFace2 *This, LPDIRECT3DRMMATERIAL2 a0) {
  rm_mat *x0 = (rm_mat *)rm_from(a0, RM_KIND_MAT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_face_SetMaterial(RM_SELF(This, rm_face, if2), x0);
}

/* IDirect3DRMFace2::SetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_SetTextureTopology(IDirect3DRMFace2 *This, BOOL a0, BOOL a1) {
  return rm_face_SetTextureTopology(RM_SELF(This, rm_face, if2), a0, a1);
}

/* IDirect3DRMFace2::GetVertex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetVertex(IDirect3DRMFace2 *This, DWORD a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  return rm_face_GetVertex(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::GetVertices. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetVertices(IDirect3DRMFace2 *This, DWORD FAR * a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  return rm_face_GetVertices(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::GetTextureCoordinates. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetTextureCoordinates(IDirect3DRMFace2 *This, DWORD a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_face_GetTextureCoordinates(RM_SELF(This, rm_face, if2), a0, a1, a2);
}

/* IDirect3DRMFace2::GetTextureTopology. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetTextureTopology(IDirect3DRMFace2 *This, BOOL FAR * a0, BOOL FAR * a1) {
  return rm_face_GetTextureTopology(RM_SELF(This, rm_face, if2), a0, a1);
}

/* IDirect3DRMFace2::GetNormal. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetNormal(IDirect3DRMFace2 *This, LPD3DVECTOR a0) {
  return rm_face_GetNormal(RM_SELF(This, rm_face, if2), a0);
}

/* IDirect3DRMFace2::GetTexture. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetTexture(IDirect3DRMFace2 *This, LPDIRECT3DRMTEXTURE3 FAR * a0) {
  rm_tex *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_face_GetTexture(RM_SELF(This, rm_face, if2), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMFace2::GetMaterial. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMFace2_GetMaterial(IDirect3DRMFace2 *This, LPDIRECT3DRMMATERIAL2 FAR * a0) {
  rm_mat *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_face_GetMaterial(RM_SELF(This, rm_face, if2), &x0);
  *a0 = x0 ? &x0->if2 : NULL;
  return r;
}

/* IDirect3DRMFace2::GetVertexCount. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace2_GetVertexCount(IDirect3DRMFace2 *This) {
  return rm_face_GetVertexCount(RM_SELF(This, rm_face, if2));
}

/* IDirect3DRMFace2::GetVertexIndex. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace2_GetVertexIndex(IDirect3DRMFace2 *This, DWORD a0) {
  return rm_face_GetVertexIndex(RM_SELF(This, rm_face, if2), a0);
}

/* IDirect3DRMFace2::GetTextureCoordinateIndex. */
static int STDMETHODCALLTYPE t_IDirect3DRMFace2_GetTextureCoordinateIndex(IDirect3DRMFace2 *This, DWORD a0) {
  return rm_face_GetTextureCoordinateIndex(RM_SELF(This, rm_face, if2), a0);
}

/* IDirect3DRMFace2::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMFace2_GetColor(IDirect3DRMFace2 *This) {
  return rm_face_GetColor(RM_SELF(This, rm_face, if2));
}

/* IDirect3DRMLight::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_QueryInterface(IDirect3DRMLight *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_light, if1)->hdr, a0, a1);
}

/* IDirect3DRMLight::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMLight_AddRef(IDirect3DRMLight *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_light, if1)->hdr);
}

/* IDirect3DRMLight::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMLight_Release(IDirect3DRMLight *This) {
  return rm_obj_Release(&RM_SELF(This, rm_light, if1)->hdr);
}

/* IDirect3DRMLight::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_Clone(IDirect3DRMLight *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_light, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMLight::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_AddDestroyCallback(IDirect3DRMLight *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_light, if1)->hdr, a0, a1);
}

/* IDirect3DRMLight::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_DeleteDestroyCallback(IDirect3DRMLight *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_light, if1)->hdr, a0, a1);
}

/* IDirect3DRMLight::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetAppData(IDirect3DRMLight *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_light, if1)->hdr, a0);
}

/* IDirect3DRMLight::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMLight_GetAppData(IDirect3DRMLight *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_light, if1)->hdr);
}

/* IDirect3DRMLight::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetName(IDirect3DRMLight *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_light, if1)->hdr, a0);
}

/* IDirect3DRMLight::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_GetName(IDirect3DRMLight *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_light, if1)->hdr, a0, a1);
}

/* IDirect3DRMLight::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_GetClassName(IDirect3DRMLight *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_light, if1)->hdr, a0, a1);
}

/* IDirect3DRMLight::SetType. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetType(IDirect3DRMLight *This, D3DRMLIGHTTYPE a0) {
  return rm_light_SetType(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetColor(IDirect3DRMLight *This, D3DCOLOR a0) {
  return rm_light_SetColor(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetColorRGB. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetColorRGB(IDirect3DRMLight *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_light_SetColorRGB(RM_SELF(This, rm_light, if1), a0, a1, a2);
}

/* IDirect3DRMLight::SetRange. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetRange(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetRange(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetUmbra. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetUmbra(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetUmbra(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetPenumbra. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetPenumbra(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetPenumbra(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetConstantAttenuation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetConstantAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetConstantAttenuation(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetLinearAttenuation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetLinearAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetLinearAttenuation(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::SetQuadraticAttenuation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetQuadraticAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_light_SetQuadraticAttenuation(RM_SELF(This, rm_light, if1), a0);
}

/* IDirect3DRMLight::GetRange. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetRange(IDirect3DRMLight *This) {
  return rm_light_GetRange(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetUmbra. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetUmbra(IDirect3DRMLight *This) {
  return rm_light_GetUmbra(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetPenumbra. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetPenumbra(IDirect3DRMLight *This) {
  return rm_light_GetPenumbra(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetConstantAttenuation. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetConstantAttenuation(IDirect3DRMLight *This) {
  return rm_light_GetConstantAttenuation(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetLinearAttenuation. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetLinearAttenuation(IDirect3DRMLight *This) {
  return rm_light_GetLinearAttenuation(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetQuadraticAttenuation. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMLight_GetQuadraticAttenuation(IDirect3DRMLight *This) {
  return rm_light_GetQuadraticAttenuation(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMLight_GetColor(IDirect3DRMLight *This) {
  return rm_light_GetColor(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::GetType. */
static D3DRMLIGHTTYPE STDMETHODCALLTYPE t_IDirect3DRMLight_GetType(IDirect3DRMLight *This) {
  return rm_light_GetType(RM_SELF(This, rm_light, if1));
}

/* IDirect3DRMLight::SetEnableFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_SetEnableFrame(IDirect3DRMLight *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_light_SetEnableFrame(RM_SELF(This, rm_light, if1), x0);
}

/* IDirect3DRMLight::GetEnableFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMLight_GetEnableFrame(IDirect3DRMLight *This, LPDIRECT3DRMFRAME FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_light_GetEnableFrame(RM_SELF(This, rm_light, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMTexture::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_QueryInterface(IDirect3DRMTexture *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture_AddRef(IDirect3DRMTexture *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_tex, if1)->hdr);
}

/* IDirect3DRMTexture::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture_Release(IDirect3DRMTexture *This) {
  return rm_obj_Release(&RM_SELF(This, rm_tex, if1)->hdr);
}

/* IDirect3DRMTexture::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_Clone(IDirect3DRMTexture *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_AddDestroyCallback(IDirect3DRMTexture *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_DeleteDestroyCallback(IDirect3DRMTexture *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetAppData(IDirect3DRMTexture *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_tex, if1)->hdr, a0);
}

/* IDirect3DRMTexture::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture_GetAppData(IDirect3DRMTexture *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_tex, if1)->hdr);
}

/* IDirect3DRMTexture::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetName(IDirect3DRMTexture *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_tex, if1)->hdr, a0);
}

/* IDirect3DRMTexture::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_GetName(IDirect3DRMTexture *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_GetClassName(IDirect3DRMTexture *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_tex, if1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::InitFromFile. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_InitFromFile(IDirect3DRMTexture *This, const char FAR * a0) {
  return rm_tex_InitFromFile(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::InitFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_InitFromSurface(IDirect3DRMTexture *This, LPDIRECTDRAWSURFACE a0) {
  return rm_tex_InitFromSurface(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::InitFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_InitFromResource(IDirect3DRMTexture *This, HRSRC a0) {
  return rm_tex_InitFromResource(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::Changed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_Changed(IDirect3DRMTexture *This, BOOL a0, BOOL a1) {
  return rm_tex_Changed(RM_SELF(This, rm_tex, if1), a0, a1);
}

/* IDirect3DRMTexture::SetColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetColors(IDirect3DRMTexture *This, DWORD a0) {
  return rm_tex_SetColors(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetShades(IDirect3DRMTexture *This, DWORD a0) {
  return rm_tex_SetShades(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::SetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetDecalSize(IDirect3DRMTexture *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_tex_SetDecalSize(RM_SELF(This, rm_tex, if1), a0, a1);
}

/* IDirect3DRMTexture::SetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetDecalOrigin(IDirect3DRMTexture *This, LONG a0, LONG a1) {
  return rm_tex_SetDecalOrigin(RM_SELF(This, rm_tex, if1), a0, a1);
}

/* IDirect3DRMTexture::SetDecalScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetDecalScale(IDirect3DRMTexture *This, DWORD a0) {
  return rm_tex_SetDecalScale(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::SetDecalTransparency. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetDecalTransparency(IDirect3DRMTexture *This, BOOL a0) {
  return rm_tex_SetDecalTransparency(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::SetDecalTransparentColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_SetDecalTransparentColor(IDirect3DRMTexture *This, D3DCOLOR a0) {
  return rm_tex_SetDecalTransparentColor(RM_SELF(This, rm_tex, if1), a0);
}

/* IDirect3DRMTexture::GetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_GetDecalSize(IDirect3DRMTexture *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  return rm_tex_GetDecalSize(RM_SELF(This, rm_tex, if1), a0, a1);
}

/* IDirect3DRMTexture::GetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture_GetDecalOrigin(IDirect3DRMTexture *This, LONG FAR * a0, LONG FAR * a1) {
  return rm_tex_GetDecalOrigin(RM_SELF(This, rm_tex, if1), a0, a1);
}

/* IDirect3DRMTexture::GetImage. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE t_IDirect3DRMTexture_GetImage(IDirect3DRMTexture *This) {
  return rm_tex_GetImage(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture_GetShades(IDirect3DRMTexture *This) {
  return rm_tex_GetShades(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture::GetColors. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture_GetColors(IDirect3DRMTexture *This) {
  return rm_tex_GetColors(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture::GetDecalScale. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture_GetDecalScale(IDirect3DRMTexture *This) {
  return rm_tex_GetDecalScale(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture::GetDecalTransparency. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMTexture_GetDecalTransparency(IDirect3DRMTexture *This) {
  return rm_tex_GetDecalTransparency(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture::GetDecalTransparentColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMTexture_GetDecalTransparentColor(IDirect3DRMTexture *This) {
  return rm_tex_GetDecalTransparentColor(RM_SELF(This, rm_tex, if1));
}

/* IDirect3DRMTexture2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_QueryInterface(IDirect3DRMTexture2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture2_AddRef(IDirect3DRMTexture2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_tex, if2)->hdr);
}

/* IDirect3DRMTexture2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture2_Release(IDirect3DRMTexture2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_tex, if2)->hdr);
}

/* IDirect3DRMTexture2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_Clone(IDirect3DRMTexture2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_AddDestroyCallback(IDirect3DRMTexture2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_DeleteDestroyCallback(IDirect3DRMTexture2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetAppData(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_tex, if2)->hdr, a0);
}

/* IDirect3DRMTexture2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetAppData(IDirect3DRMTexture2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_tex, if2)->hdr);
}

/* IDirect3DRMTexture2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetName(IDirect3DRMTexture2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_tex, if2)->hdr, a0);
}

/* IDirect3DRMTexture2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetName(IDirect3DRMTexture2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetClassName(IDirect3DRMTexture2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_tex, if2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::InitFromFile. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_InitFromFile(IDirect3DRMTexture2 *This, const char FAR * a0) {
  return rm_tex_InitFromFile(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::InitFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_InitFromSurface(IDirect3DRMTexture2 *This, LPDIRECTDRAWSURFACE a0) {
  return rm_tex_InitFromSurface(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::InitFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_InitFromResource(IDirect3DRMTexture2 *This, HRSRC a0) {
  return rm_tex_InitFromResource(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::Changed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_Changed(IDirect3DRMTexture2 *This, BOOL a0, BOOL a1) {
  return rm_tex_Changed(RM_SELF(This, rm_tex, if2), a0, a1);
}

/* IDirect3DRMTexture2::SetColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetColors(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_tex_SetColors(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetShades(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_tex_SetShades(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::SetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetDecalSize(IDirect3DRMTexture2 *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_tex_SetDecalSize(RM_SELF(This, rm_tex, if2), a0, a1);
}

/* IDirect3DRMTexture2::SetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetDecalOrigin(IDirect3DRMTexture2 *This, LONG a0, LONG a1) {
  return rm_tex_SetDecalOrigin(RM_SELF(This, rm_tex, if2), a0, a1);
}

/* IDirect3DRMTexture2::SetDecalScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetDecalScale(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_tex_SetDecalScale(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::SetDecalTransparency. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetDecalTransparency(IDirect3DRMTexture2 *This, BOOL a0) {
  return rm_tex_SetDecalTransparency(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::SetDecalTransparentColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_SetDecalTransparentColor(IDirect3DRMTexture2 *This, D3DCOLOR a0) {
  return rm_tex_SetDecalTransparentColor(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::GetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetDecalSize(IDirect3DRMTexture2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  return rm_tex_GetDecalSize(RM_SELF(This, rm_tex, if2), a0, a1);
}

/* IDirect3DRMTexture2::GetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetDecalOrigin(IDirect3DRMTexture2 *This, LONG FAR * a0, LONG FAR * a1) {
  return rm_tex_GetDecalOrigin(RM_SELF(This, rm_tex, if2), a0, a1);
}

/* IDirect3DRMTexture2::GetImage. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetImage(IDirect3DRMTexture2 *This) {
  return rm_tex_GetImage(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetShades(IDirect3DRMTexture2 *This) {
  return rm_tex_GetShades(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::GetColors. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetColors(IDirect3DRMTexture2 *This) {
  return rm_tex_GetColors(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::GetDecalScale. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetDecalScale(IDirect3DRMTexture2 *This) {
  return rm_tex_GetDecalScale(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::GetDecalTransparency. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetDecalTransparency(IDirect3DRMTexture2 *This) {
  return rm_tex_GetDecalTransparency(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::GetDecalTransparentColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMTexture2_GetDecalTransparentColor(IDirect3DRMTexture2 *This) {
  return rm_tex_GetDecalTransparentColor(RM_SELF(This, rm_tex, if2));
}

/* IDirect3DRMTexture2::InitFromImage. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_InitFromImage(IDirect3DRMTexture2 *This, LPD3DRMIMAGE a0) {
  return rm_tex_InitFromImage(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture2::InitFromResource2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_InitFromResource2(IDirect3DRMTexture2 *This, HMODULE a0, LPCSTR a1, LPCSTR a2) {
  return rm_tex_InitFromResource2(RM_SELF(This, rm_tex, if2), a0, a1, a2);
}

/* IDirect3DRMTexture2::GenerateMIPMap. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture2_GenerateMIPMap(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_tex_GenerateMIPMap(RM_SELF(This, rm_tex, if2), a0);
}

/* IDirect3DRMTexture3::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_QueryInterface(IDirect3DRMTexture3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture3_AddRef(IDirect3DRMTexture3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_tex, if3)->hdr);
}

/* IDirect3DRMTexture3::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMTexture3_Release(IDirect3DRMTexture3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_tex, if3)->hdr);
}

/* IDirect3DRMTexture3::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_Clone(IDirect3DRMTexture3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture3::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_AddDestroyCallback(IDirect3DRMTexture3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_DeleteDestroyCallback(IDirect3DRMTexture3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetAppData(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_tex, if3)->hdr, a0);
}

/* IDirect3DRMTexture3::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetAppData(IDirect3DRMTexture3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_tex, if3)->hdr);
}

/* IDirect3DRMTexture3::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetName(IDirect3DRMTexture3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_tex, if3)->hdr, a0);
}

/* IDirect3DRMTexture3::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetName(IDirect3DRMTexture3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetClassName(IDirect3DRMTexture3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_tex, if3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::InitFromFile. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_InitFromFile(IDirect3DRMTexture3 *This, const char FAR * a0) {
  return rm_tex_InitFromFile(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::InitFromSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_InitFromSurface(IDirect3DRMTexture3 *This, LPDIRECTDRAWSURFACE a0) {
  return rm_tex_InitFromSurface(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::InitFromResource. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_InitFromResource(IDirect3DRMTexture3 *This, HRSRC a0) {
  return rm_tex_InitFromResource(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::Changed. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_Changed(IDirect3DRMTexture3 *This, DWORD a0, DWORD a1, LPRECT a2) {
  return rm_tex_Changed3(RM_SELF(This, rm_tex, if3), a0, a1, a2);
}

/* IDirect3DRMTexture3::SetColors. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetColors(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_tex_SetColors(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::SetShades. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetShades(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_tex_SetShades(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::SetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDecalSize(IDirect3DRMTexture3 *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_tex_SetDecalSize(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::SetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDecalOrigin(IDirect3DRMTexture3 *This, LONG a0, LONG a1) {
  return rm_tex_SetDecalOrigin(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::SetDecalScale. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDecalScale(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_tex_SetDecalScale(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::SetDecalTransparency. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDecalTransparency(IDirect3DRMTexture3 *This, BOOL a0) {
  return rm_tex_SetDecalTransparency(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::SetDecalTransparentColor. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDecalTransparentColor(IDirect3DRMTexture3 *This, D3DCOLOR a0) {
  return rm_tex_SetDecalTransparentColor(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::GetDecalSize. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetDecalSize(IDirect3DRMTexture3 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  return rm_tex_GetDecalSize(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::GetDecalOrigin. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetDecalOrigin(IDirect3DRMTexture3 *This, LONG FAR * a0, LONG FAR * a1) {
  return rm_tex_GetDecalOrigin(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::GetImage. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetImage(IDirect3DRMTexture3 *This) {
  return rm_tex_GetImage(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::GetShades. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetShades(IDirect3DRMTexture3 *This) {
  return rm_tex_GetShades(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::GetColors. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetColors(IDirect3DRMTexture3 *This) {
  return rm_tex_GetColors(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::GetDecalScale. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetDecalScale(IDirect3DRMTexture3 *This) {
  return rm_tex_GetDecalScale(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::GetDecalTransparency. */
static BOOL STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetDecalTransparency(IDirect3DRMTexture3 *This) {
  return rm_tex_GetDecalTransparency(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::GetDecalTransparentColor. */
static D3DCOLOR STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetDecalTransparentColor(IDirect3DRMTexture3 *This) {
  return rm_tex_GetDecalTransparentColor(RM_SELF(This, rm_tex, if3));
}

/* IDirect3DRMTexture3::InitFromImage. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_InitFromImage(IDirect3DRMTexture3 *This, LPD3DRMIMAGE a0) {
  return rm_tex_InitFromImage(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::InitFromResource2. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_InitFromResource2(IDirect3DRMTexture3 *This, HMODULE a0, LPCSTR a1, LPCSTR a2) {
  return rm_tex_InitFromResource2(RM_SELF(This, rm_tex, if3), a0, a1, a2);
}

/* IDirect3DRMTexture3::GenerateMIPMap. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GenerateMIPMap(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_tex_GenerateMIPMap(RM_SELF(This, rm_tex, if3), a0);
}

/* IDirect3DRMTexture3::GetSurface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetSurface(IDirect3DRMTexture3 *This, DWORD a0, LPDIRECTDRAWSURFACE FAR * a1) {
  return rm_tex_GetSurface(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::SetCacheOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetCacheOptions(IDirect3DRMTexture3 *This, LONG a0, DWORD a1) {
  return rm_tex_SetCacheOptions(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::GetCacheOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_GetCacheOptions(IDirect3DRMTexture3 *This, LPLONG a0, LPDWORD a1) {
  return rm_tex_GetCacheOptions(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::SetDownsampleCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetDownsampleCallback(IDirect3DRMTexture3 *This, D3DRMDOWNSAMPLECALLBACK a0, LPVOID a1) {
  return rm_tex_SetDownsampleCallback(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMTexture3::SetValidationCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMTexture3_SetValidationCallback(IDirect3DRMTexture3 *This, D3DRMVALIDATIONCALLBACK a0, LPVOID a1) {
  return rm_tex_SetValidationCallback(RM_SELF(This, rm_tex, if3), a0, a1);
}

/* IDirect3DRMWrap::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_QueryInterface(IDirect3DRMWrap *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1);
}

/* IDirect3DRMWrap::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMWrap_AddRef(IDirect3DRMWrap *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_wrap, if1)->hdr);
}

/* IDirect3DRMWrap::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMWrap_Release(IDirect3DRMWrap *This) {
  return rm_obj_Release(&RM_SELF(This, rm_wrap, if1)->hdr);
}

/* IDirect3DRMWrap::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_Clone(IDirect3DRMWrap *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMWrap::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_AddDestroyCallback(IDirect3DRMWrap *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1);
}

/* IDirect3DRMWrap::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_DeleteDestroyCallback(IDirect3DRMWrap *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1);
}

/* IDirect3DRMWrap::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_SetAppData(IDirect3DRMWrap *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_wrap, if1)->hdr, a0);
}

/* IDirect3DRMWrap::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMWrap_GetAppData(IDirect3DRMWrap *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_wrap, if1)->hdr);
}

/* IDirect3DRMWrap::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_SetName(IDirect3DRMWrap *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_wrap, if1)->hdr, a0);
}

/* IDirect3DRMWrap::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_GetName(IDirect3DRMWrap *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1);
}

/* IDirect3DRMWrap::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_GetClassName(IDirect3DRMWrap *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_wrap, if1)->hdr, a0, a1);
}

/* IDirect3DRMWrap::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_Init(IDirect3DRMWrap *This, D3DRMWRAPTYPE a0, LPDIRECT3DRMFRAME a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7, D3DVALUE a8, D3DVALUE a9, D3DVALUE a10, D3DVALUE a11, D3DVALUE a12, D3DVALUE a13, D3DVALUE a14) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_wrap_Init(RM_SELF(This, rm_wrap, if1), a0, x1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14);
}

/* IDirect3DRMWrap::Apply. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_Apply(IDirect3DRMWrap *This, LPDIRECT3DRMOBJECT a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_wrap_Apply(RM_SELF(This, rm_wrap, if1), x0);
}

/* IDirect3DRMWrap::ApplyRelative. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMWrap_ApplyRelative(IDirect3DRMWrap *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMOBJECT a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_obj *x1 = (rm_obj *)rm_from(a1, RM_KIND_OBJ);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_wrap_ApplyRelative(RM_SELF(This, rm_wrap, if1), x0, x1);
}

/* IDirect3DRMMaterial::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_QueryInterface(IDirect3DRMMaterial *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMaterial_AddRef(IDirect3DRMMaterial *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mat, if1)->hdr);
}

/* IDirect3DRMMaterial::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMaterial_Release(IDirect3DRMMaterial *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mat, if1)->hdr);
}

/* IDirect3DRMMaterial::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_Clone(IDirect3DRMMaterial *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMMaterial::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_AddDestroyCallback(IDirect3DRMMaterial *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_DeleteDestroyCallback(IDirect3DRMMaterial *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_SetAppData(IDirect3DRMMaterial *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mat, if1)->hdr, a0);
}

/* IDirect3DRMMaterial::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetAppData(IDirect3DRMMaterial *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mat, if1)->hdr);
}

/* IDirect3DRMMaterial::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_SetName(IDirect3DRMMaterial *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mat, if1)->hdr, a0);
}

/* IDirect3DRMMaterial::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetName(IDirect3DRMMaterial *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetClassName(IDirect3DRMMaterial *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mat, if1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::SetPower. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_SetPower(IDirect3DRMMaterial *This, D3DVALUE a0) {
  return rm_mat_SetPower(RM_SELF(This, rm_mat, if1), a0);
}

/* IDirect3DRMMaterial::SetSpecular. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_SetSpecular(IDirect3DRMMaterial *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mat_SetSpecular(RM_SELF(This, rm_mat, if1), a0, a1, a2);
}

/* IDirect3DRMMaterial::SetEmissive. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_SetEmissive(IDirect3DRMMaterial *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mat_SetEmissive(RM_SELF(This, rm_mat, if1), a0, a1, a2);
}

/* IDirect3DRMMaterial::GetPower. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetPower(IDirect3DRMMaterial *This) {
  return rm_mat_GetPower(RM_SELF(This, rm_mat, if1));
}

/* IDirect3DRMMaterial::GetSpecular. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetSpecular(IDirect3DRMMaterial *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mat_GetSpecular(RM_SELF(This, rm_mat, if1), a0, a1, a2);
}

/* IDirect3DRMMaterial::GetEmissive. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial_GetEmissive(IDirect3DRMMaterial *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mat_GetEmissive(RM_SELF(This, rm_mat, if1), a0, a1, a2);
}

/* IDirect3DRMMaterial2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_QueryInterface(IDirect3DRMMaterial2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMaterial2_AddRef(IDirect3DRMMaterial2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_mat, if2)->hdr);
}

/* IDirect3DRMMaterial2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMMaterial2_Release(IDirect3DRMMaterial2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_mat, if2)->hdr);
}

/* IDirect3DRMMaterial2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_Clone(IDirect3DRMMaterial2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMMaterial2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_AddDestroyCallback(IDirect3DRMMaterial2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_DeleteDestroyCallback(IDirect3DRMMaterial2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetAppData(IDirect3DRMMaterial2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_mat, if2)->hdr, a0);
}

/* IDirect3DRMMaterial2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetAppData(IDirect3DRMMaterial2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_mat, if2)->hdr);
}

/* IDirect3DRMMaterial2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetName(IDirect3DRMMaterial2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_mat, if2)->hdr, a0);
}

/* IDirect3DRMMaterial2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetName(IDirect3DRMMaterial2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetClassName(IDirect3DRMMaterial2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_mat, if2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::SetPower. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetPower(IDirect3DRMMaterial2 *This, D3DVALUE a0) {
  return rm_mat_SetPower(RM_SELF(This, rm_mat, if2), a0);
}

/* IDirect3DRMMaterial2::SetSpecular. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetSpecular(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mat_SetSpecular(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::SetEmissive. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetEmissive(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mat_SetEmissive(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::GetPower. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetPower(IDirect3DRMMaterial2 *This) {
  return rm_mat_GetPower(RM_SELF(This, rm_mat, if2));
}

/* IDirect3DRMMaterial2::GetSpecular. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetSpecular(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mat_GetSpecular(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::GetEmissive. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetEmissive(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mat_GetEmissive(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::GetAmbient. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_GetAmbient(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  return rm_mat_GetAmbient(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::SetAmbient. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMMaterial2_SetAmbient(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_mat_SetAmbient(RM_SELF(This, rm_mat, if2), a0, a1, a2);
}

/* IDirect3DRMAnimation::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_QueryInterface(IDirect3DRMAnimation *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimation::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimation_AddRef(IDirect3DRMAnimation *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_anim, if1)->hdr);
}

/* IDirect3DRMAnimation::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimation_Release(IDirect3DRMAnimation *This) {
  return rm_obj_Release(&RM_SELF(This, rm_anim, if1)->hdr);
}

/* IDirect3DRMAnimation::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_Clone(IDirect3DRMAnimation *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMAnimation::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_AddDestroyCallback(IDirect3DRMAnimation *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimation::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_DeleteDestroyCallback(IDirect3DRMAnimation *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimation::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_SetAppData(IDirect3DRMAnimation *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_anim, if1)->hdr, a0);
}

/* IDirect3DRMAnimation::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMAnimation_GetAppData(IDirect3DRMAnimation *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_anim, if1)->hdr);
}

/* IDirect3DRMAnimation::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_SetName(IDirect3DRMAnimation *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_anim, if1)->hdr, a0);
}

/* IDirect3DRMAnimation::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_GetName(IDirect3DRMAnimation *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimation::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_GetClassName(IDirect3DRMAnimation *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_anim, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimation::SetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_SetOptions(IDirect3DRMAnimation *This, D3DRMANIMATIONOPTIONS a0) {
  return rm_anim_SetOptions(RM_SELF(This, rm_anim, if1), a0);
}

/* IDirect3DRMAnimation::AddRotateKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_AddRotateKey(IDirect3DRMAnimation *This, D3DVALUE a0, D3DRMQUATERNION FAR * a1) {
  return rm_anim_AddRotateKey(RM_SELF(This, rm_anim, if1), a0, a1);
}

/* IDirect3DRMAnimation::AddPositionKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_AddPositionKey(IDirect3DRMAnimation *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_anim_AddPositionKey(RM_SELF(This, rm_anim, if1), a0, a1, a2, a3);
}

/* IDirect3DRMAnimation::AddScaleKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_AddScaleKey(IDirect3DRMAnimation *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_anim_AddScaleKey(RM_SELF(This, rm_anim, if1), a0, a1, a2, a3);
}

/* IDirect3DRMAnimation::DeleteKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_DeleteKey(IDirect3DRMAnimation *This, D3DVALUE a0) {
  return rm_anim_DeleteKey(RM_SELF(This, rm_anim, if1), a0);
}

/* IDirect3DRMAnimation::SetFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_SetFrame(IDirect3DRMAnimation *This, LPDIRECT3DRMFRAME a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_anim_SetFrame(RM_SELF(This, rm_anim, if1), x0);
}

/* IDirect3DRMAnimation::SetTime. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation_SetTime(IDirect3DRMAnimation *This, D3DVALUE a0) {
  return rm_anim_SetTime(RM_SELF(This, rm_anim, if1), a0);
}

/* IDirect3DRMAnimation::GetOptions. */
static D3DRMANIMATIONOPTIONS STDMETHODCALLTYPE t_IDirect3DRMAnimation_GetOptions(IDirect3DRMAnimation *This) {
  return rm_anim_GetOptions(RM_SELF(This, rm_anim, if1));
}

/* IDirect3DRMAnimation2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_QueryInterface(IDirect3DRMAnimation2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimation2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddRef(IDirect3DRMAnimation2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_anim, if2)->hdr);
}

/* IDirect3DRMAnimation2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimation2_Release(IDirect3DRMAnimation2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_anim, if2)->hdr);
}

/* IDirect3DRMAnimation2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_Clone(IDirect3DRMAnimation2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMAnimation2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddDestroyCallback(IDirect3DRMAnimation2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimation2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_DeleteDestroyCallback(IDirect3DRMAnimation2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimation2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_SetAppData(IDirect3DRMAnimation2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_anim, if2)->hdr, a0);
}

/* IDirect3DRMAnimation2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetAppData(IDirect3DRMAnimation2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_anim, if2)->hdr);
}

/* IDirect3DRMAnimation2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_SetName(IDirect3DRMAnimation2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_anim, if2)->hdr, a0);
}

/* IDirect3DRMAnimation2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetName(IDirect3DRMAnimation2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimation2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetClassName(IDirect3DRMAnimation2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_anim, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimation2::SetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_SetOptions(IDirect3DRMAnimation2 *This, D3DRMANIMATIONOPTIONS a0) {
  return rm_anim_SetOptions(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::AddRotateKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddRotateKey(IDirect3DRMAnimation2 *This, D3DVALUE a0, D3DRMQUATERNION FAR * a1) {
  return rm_anim_AddRotateKey(RM_SELF(This, rm_anim, if2), a0, a1);
}

/* IDirect3DRMAnimation2::AddPositionKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddPositionKey(IDirect3DRMAnimation2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_anim_AddPositionKey(RM_SELF(This, rm_anim, if2), a0, a1, a2, a3);
}

/* IDirect3DRMAnimation2::AddScaleKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddScaleKey(IDirect3DRMAnimation2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_anim_AddScaleKey(RM_SELF(This, rm_anim, if2), a0, a1, a2, a3);
}

/* IDirect3DRMAnimation2::DeleteKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_DeleteKey(IDirect3DRMAnimation2 *This, D3DVALUE a0) {
  return rm_anim_DeleteKey(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::SetFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_SetFrame(IDirect3DRMAnimation2 *This, LPDIRECT3DRMFRAME3 a0) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_anim_SetFrame(RM_SELF(This, rm_anim, if2), x0);
}

/* IDirect3DRMAnimation2::SetTime. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_SetTime(IDirect3DRMAnimation2 *This, D3DVALUE a0) {
  return rm_anim_SetTime(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::GetOptions. */
static D3DRMANIMATIONOPTIONS STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetOptions(IDirect3DRMAnimation2 *This) {
  return rm_anim_GetOptions(RM_SELF(This, rm_anim, if2));
}

/* IDirect3DRMAnimation2::GetFrame. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetFrame(IDirect3DRMAnimation2 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  rm_frame *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_anim_GetFrame(RM_SELF(This, rm_anim, if2), &x0);
  *a0 = x0 ? &x0->if3 : NULL;
  return r;
}

/* IDirect3DRMAnimation2::DeleteKeyByID. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_DeleteKeyByID(IDirect3DRMAnimation2 *This, DWORD a0) {
  return rm_anim_DeleteKeyByID(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::AddKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_AddKey(IDirect3DRMAnimation2 *This, LPD3DRMANIMATIONKEY a0) {
  return rm_anim_AddKey(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::ModifyKey. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_ModifyKey(IDirect3DRMAnimation2 *This, LPD3DRMANIMATIONKEY a0) {
  return rm_anim_ModifyKey(RM_SELF(This, rm_anim, if2), a0);
}

/* IDirect3DRMAnimation2::GetKeys. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimation2_GetKeys(IDirect3DRMAnimation2 *This, D3DVALUE a0, D3DVALUE a1, DWORD FAR * a2, LPD3DRMANIMATIONKEY a3) {
  return rm_anim_GetKeys(RM_SELF(This, rm_anim, if2), a0, a1, a2, a3);
}

/* IDirect3DRMAnimationSet::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_QueryInterface(IDirect3DRMAnimationSet *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_AddRef(IDirect3DRMAnimationSet *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_aset, if1)->hdr);
}

/* IDirect3DRMAnimationSet::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_Release(IDirect3DRMAnimationSet *This) {
  return rm_obj_Release(&RM_SELF(This, rm_aset, if1)->hdr);
}

/* IDirect3DRMAnimationSet::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_Clone(IDirect3DRMAnimationSet *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMAnimationSet::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_AddDestroyCallback(IDirect3DRMAnimationSet *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_DeleteDestroyCallback(IDirect3DRMAnimationSet *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_SetAppData(IDirect3DRMAnimationSet *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_aset, if1)->hdr, a0);
}

/* IDirect3DRMAnimationSet::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_GetAppData(IDirect3DRMAnimationSet *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_aset, if1)->hdr);
}

/* IDirect3DRMAnimationSet::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_SetName(IDirect3DRMAnimationSet *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_aset, if1)->hdr, a0);
}

/* IDirect3DRMAnimationSet::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_GetName(IDirect3DRMAnimationSet *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_GetClassName(IDirect3DRMAnimationSet *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_aset, if1)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet::AddAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_AddAnimation(IDirect3DRMAnimationSet *This, LPDIRECT3DRMANIMATION a0) {
  rm_anim *x0 = (rm_anim *)rm_from(a0, RM_KIND_ANIM);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_aset_AddAnimation(RM_SELF(This, rm_aset, if1), x0);
}

/* IDirect3DRMAnimationSet::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_Load(IDirect3DRMAnimationSet *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4, LPDIRECT3DRMFRAME a5) {
  rm_frame *x5 = (rm_frame *)rm_from(a5, RM_KIND_FRAME);
  if (a5 && !x5)
    return D3DRMERR_BADOBJECT;
  return rm_aset_Load(RM_SELF(This, rm_aset, if1), a0, a1, a2, a3, a4, x5);
}

/* IDirect3DRMAnimationSet::DeleteAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_DeleteAnimation(IDirect3DRMAnimationSet *This, LPDIRECT3DRMANIMATION a0) {
  rm_anim *x0 = (rm_anim *)rm_from(a0, RM_KIND_ANIM);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_aset_DeleteAnimation(RM_SELF(This, rm_aset, if1), x0);
}

/* IDirect3DRMAnimationSet::SetTime. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet_SetTime(IDirect3DRMAnimationSet *This, D3DVALUE a0) {
  return rm_aset_SetTime(RM_SELF(This, rm_aset, if1), a0);
}

/* IDirect3DRMAnimationSet2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_QueryInterface(IDirect3DRMAnimationSet2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_AddRef(IDirect3DRMAnimationSet2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_aset, if2)->hdr);
}

/* IDirect3DRMAnimationSet2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_Release(IDirect3DRMAnimationSet2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_aset, if2)->hdr);
}

/* IDirect3DRMAnimationSet2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_Clone(IDirect3DRMAnimationSet2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMAnimationSet2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_AddDestroyCallback(IDirect3DRMAnimationSet2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_DeleteDestroyCallback(IDirect3DRMAnimationSet2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_SetAppData(IDirect3DRMAnimationSet2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_aset, if2)->hdr, a0);
}

/* IDirect3DRMAnimationSet2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_GetAppData(IDirect3DRMAnimationSet2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_aset, if2)->hdr);
}

/* IDirect3DRMAnimationSet2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_SetName(IDirect3DRMAnimationSet2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_aset, if2)->hdr, a0);
}

/* IDirect3DRMAnimationSet2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_GetName(IDirect3DRMAnimationSet2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_GetClassName(IDirect3DRMAnimationSet2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_aset, if2)->hdr, a0, a1);
}

/* IDirect3DRMAnimationSet2::AddAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_AddAnimation(IDirect3DRMAnimationSet2 *This, LPDIRECT3DRMANIMATION2 a0) {
  rm_anim *x0 = (rm_anim *)rm_from(a0, RM_KIND_ANIM);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_aset_AddAnimation(RM_SELF(This, rm_aset, if2), x0);
}

/* IDirect3DRMAnimationSet2::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_Load(IDirect3DRMAnimationSet2 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURE3CALLBACK a3, LPVOID a4, LPDIRECT3DRMFRAME3 a5) {
  rm_frame *x5 = (rm_frame *)rm_from(a5, RM_KIND_FRAME);
  if (a5 && !x5)
    return D3DRMERR_BADOBJECT;
  return rm_aset_Load2(RM_SELF(This, rm_aset, if2), a0, a1, a2, a3, a4, x5);
}

/* IDirect3DRMAnimationSet2::DeleteAnimation. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_DeleteAnimation(IDirect3DRMAnimationSet2 *This, LPDIRECT3DRMANIMATION2 a0) {
  rm_anim *x0 = (rm_anim *)rm_from(a0, RM_KIND_ANIM);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_aset_DeleteAnimation(RM_SELF(This, rm_aset, if2), x0);
}

/* IDirect3DRMAnimationSet2::SetTime. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_SetTime(IDirect3DRMAnimationSet2 *This, D3DVALUE a0) {
  return rm_aset_SetTime(RM_SELF(This, rm_aset, if2), a0);
}

/* IDirect3DRMAnimationSet2::GetAnimations. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMAnimationSet2_GetAnimations(IDirect3DRMAnimationSet2 *This, LPDIRECT3DRMANIMATIONARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_aset_GetAnimations(RM_SELF(This, rm_aset, if2), &x0);
  *a0 = (LPDIRECT3DRMANIMATIONARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMUserVisual::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_QueryInterface(IDirect3DRMUserVisual *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1);
}

/* IDirect3DRMUserVisual::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMUserVisual_AddRef(IDirect3DRMUserVisual *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_uvis, if1)->hdr);
}

/* IDirect3DRMUserVisual::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMUserVisual_Release(IDirect3DRMUserVisual *This) {
  return rm_obj_Release(&RM_SELF(This, rm_uvis, if1)->hdr);
}

/* IDirect3DRMUserVisual::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_Clone(IDirect3DRMUserVisual *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMUserVisual::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_AddDestroyCallback(IDirect3DRMUserVisual *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1);
}

/* IDirect3DRMUserVisual::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_DeleteDestroyCallback(IDirect3DRMUserVisual *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1);
}

/* IDirect3DRMUserVisual::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_SetAppData(IDirect3DRMUserVisual *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_uvis, if1)->hdr, a0);
}

/* IDirect3DRMUserVisual::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMUserVisual_GetAppData(IDirect3DRMUserVisual *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_uvis, if1)->hdr);
}

/* IDirect3DRMUserVisual::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_SetName(IDirect3DRMUserVisual *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_uvis, if1)->hdr, a0);
}

/* IDirect3DRMUserVisual::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_GetName(IDirect3DRMUserVisual *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1);
}

/* IDirect3DRMUserVisual::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_GetClassName(IDirect3DRMUserVisual *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_uvis, if1)->hdr, a0, a1);
}

/* IDirect3DRMUserVisual::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMUserVisual_Init(IDirect3DRMUserVisual *This, D3DRMUSERVISUALCALLBACK a0, LPVOID a1) {
  return rm_uvis_Init(RM_SELF(This, rm_uvis, if1), a0, a1);
}

/* IDirect3DRMShadow::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_QueryInterface(IDirect3DRMShadow *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1);
}

/* IDirect3DRMShadow::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMShadow_AddRef(IDirect3DRMShadow *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_shadow, if1)->hdr);
}

/* IDirect3DRMShadow::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMShadow_Release(IDirect3DRMShadow *This) {
  return rm_obj_Release(&RM_SELF(This, rm_shadow, if1)->hdr);
}

/* IDirect3DRMShadow::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_Clone(IDirect3DRMShadow *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMShadow::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_AddDestroyCallback(IDirect3DRMShadow *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1);
}

/* IDirect3DRMShadow::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_DeleteDestroyCallback(IDirect3DRMShadow *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1);
}

/* IDirect3DRMShadow::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_SetAppData(IDirect3DRMShadow *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_shadow, if1)->hdr, a0);
}

/* IDirect3DRMShadow::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMShadow_GetAppData(IDirect3DRMShadow *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_shadow, if1)->hdr);
}

/* IDirect3DRMShadow::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_SetName(IDirect3DRMShadow *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_shadow, if1)->hdr, a0);
}

/* IDirect3DRMShadow::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_GetName(IDirect3DRMShadow *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1);
}

/* IDirect3DRMShadow::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_GetClassName(IDirect3DRMShadow *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_shadow, if1)->hdr, a0, a1);
}

/* IDirect3DRMShadow::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow_Init(IDirect3DRMShadow *This, LPDIRECT3DRMVISUAL a0, LPDIRECT3DRMLIGHT a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_light *x1 = (rm_light *)rm_from(a1, RM_KIND_LIGHT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_shadow_Init(RM_SELF(This, rm_shadow, if1), x0, x1, a2, a3, a4, a5, a6, a7);
}

/* IDirect3DRMShadow2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_QueryInterface(IDirect3DRMShadow2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1);
}

/* IDirect3DRMShadow2::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMShadow2_AddRef(IDirect3DRMShadow2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_shadow, if2)->hdr);
}

/* IDirect3DRMShadow2::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMShadow2_Release(IDirect3DRMShadow2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_shadow, if2)->hdr);
}

/* IDirect3DRMShadow2::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_Clone(IDirect3DRMShadow2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1, a2);
}

/* IDirect3DRMShadow2::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_AddDestroyCallback(IDirect3DRMShadow2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1);
}

/* IDirect3DRMShadow2::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_DeleteDestroyCallback(IDirect3DRMShadow2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1);
}

/* IDirect3DRMShadow2::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetAppData(IDirect3DRMShadow2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_shadow, if2)->hdr, a0);
}

/* IDirect3DRMShadow2::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetAppData(IDirect3DRMShadow2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_shadow, if2)->hdr);
}

/* IDirect3DRMShadow2::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetName(IDirect3DRMShadow2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_shadow, if2)->hdr, a0);
}

/* IDirect3DRMShadow2::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetName(IDirect3DRMShadow2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1);
}

/* IDirect3DRMShadow2::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetClassName(IDirect3DRMShadow2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_shadow, if2)->hdr, a0, a1);
}

/* IDirect3DRMShadow2::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_Init(IDirect3DRMShadow2 *This, LPUNKNOWN a0, LPDIRECT3DRMLIGHT a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6, D3DVALUE a7) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  rm_light *x1 = (rm_light *)rm_from(a1, RM_KIND_LIGHT);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_shadow_Init(RM_SELF(This, rm_shadow, if2), x0, x1, a2, a3, a4, a5, a6, a7);
}

/* IDirect3DRMShadow2::GetVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetVisual(IDirect3DRMShadow2 *This, LPDIRECT3DRMVISUAL FAR * a0) {
  rm_obj *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_shadow_GetVisual(RM_SELF(This, rm_shadow, if2), &x0);
  *a0 = (LPDIRECT3DRMVISUAL)(x0 ? x0->iface : NULL);
  return r;
}

/* IDirect3DRMShadow2::SetVisual. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetVisual(IDirect3DRMShadow2 *This, LPUNKNOWN a0, DWORD a1) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_shadow_SetVisual(RM_SELF(This, rm_shadow, if2), x0, a1);
}

/* IDirect3DRMShadow2::GetLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetLight(IDirect3DRMShadow2 *This, LPDIRECT3DRMLIGHT FAR * a0) {
  rm_light *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_shadow_GetLight(RM_SELF(This, rm_shadow, if2), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMShadow2::SetLight. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetLight(IDirect3DRMShadow2 *This, LPDIRECT3DRMLIGHT a0, DWORD a1) {
  rm_light *x0 = (rm_light *)rm_from(a0, RM_KIND_LIGHT);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_shadow_SetLight(RM_SELF(This, rm_shadow, if2), x0, a1);
}

/* IDirect3DRMShadow2::GetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetPlane(IDirect3DRMShadow2 *This, LPD3DVALUE a0, LPD3DVALUE a1, LPD3DVALUE a2, LPD3DVALUE a3, LPD3DVALUE a4, LPD3DVALUE a5) {
  return rm_shadow_GetPlane(RM_SELF(This, rm_shadow, if2), a0, a1, a2, a3, a4, a5);
}

/* IDirect3DRMShadow2::SetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetPlane(IDirect3DRMShadow2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, DWORD a6) {
  return rm_shadow_SetPlane(RM_SELF(This, rm_shadow, if2), a0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMShadow2::GetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_GetOptions(IDirect3DRMShadow2 *This, LPDWORD a0) {
  return rm_shadow_GetOptions(RM_SELF(This, rm_shadow, if2), a0);
}

/* IDirect3DRMShadow2::SetOptions. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMShadow2_SetOptions(IDirect3DRMShadow2 *This, DWORD a0) {
  return rm_shadow_SetOptions(RM_SELF(This, rm_shadow, if2), a0);
}

/* IDirect3DRMClippedVisual::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_QueryInterface(IDirect3DRMClippedVisual *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1);
}

/* IDirect3DRMClippedVisual::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_AddRef(IDirect3DRMClippedVisual *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_clip, if1)->hdr);
}

/* IDirect3DRMClippedVisual::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_Release(IDirect3DRMClippedVisual *This) {
  return rm_obj_Release(&RM_SELF(This, rm_clip, if1)->hdr);
}

/* IDirect3DRMClippedVisual::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_Clone(IDirect3DRMClippedVisual *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMClippedVisual::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_AddDestroyCallback(IDirect3DRMClippedVisual *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1);
}

/* IDirect3DRMClippedVisual::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_DeleteDestroyCallback(IDirect3DRMClippedVisual *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1);
}

/* IDirect3DRMClippedVisual::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_SetAppData(IDirect3DRMClippedVisual *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_clip, if1)->hdr, a0);
}

/* IDirect3DRMClippedVisual::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_GetAppData(IDirect3DRMClippedVisual *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_clip, if1)->hdr);
}

/* IDirect3DRMClippedVisual::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_SetName(IDirect3DRMClippedVisual *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_clip, if1)->hdr, a0);
}

/* IDirect3DRMClippedVisual::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_GetName(IDirect3DRMClippedVisual *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1);
}

/* IDirect3DRMClippedVisual::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_GetClassName(IDirect3DRMClippedVisual *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_clip, if1)->hdr, a0, a1);
}

/* IDirect3DRMClippedVisual::Init. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_Init(IDirect3DRMClippedVisual *This, LPDIRECT3DRMVISUAL a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_clip_Init(RM_SELF(This, rm_clip, if1), x0);
}

/* IDirect3DRMClippedVisual::AddPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_AddPlane(IDirect3DRMClippedVisual *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, LPD3DVECTOR a2, DWORD a3, LPDWORD a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_clip_AddPlane(RM_SELF(This, rm_clip, if1), x0, a1, a2, a3, a4);
}

/* IDirect3DRMClippedVisual::DeletePlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_DeletePlane(IDirect3DRMClippedVisual *This, DWORD a0, DWORD a1) {
  return rm_clip_DeletePlane(RM_SELF(This, rm_clip, if1), a0, a1);
}

/* IDirect3DRMClippedVisual::GetPlaneIDs. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_GetPlaneIDs(IDirect3DRMClippedVisual *This, LPDWORD a0, LPDWORD a1, DWORD a2) {
  return rm_clip_GetPlaneIDs(RM_SELF(This, rm_clip, if1), a0, a1, a2);
}

/* IDirect3DRMClippedVisual::GetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_GetPlane(IDirect3DRMClippedVisual *This, DWORD a0, LPDIRECT3DRMFRAME3 a1, LPD3DVECTOR a2, LPD3DVECTOR a3, DWORD a4) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_clip_GetPlane(RM_SELF(This, rm_clip, if1), a0, x1, a2, a3, a4);
}

/* IDirect3DRMClippedVisual::SetPlane. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMClippedVisual_SetPlane(IDirect3DRMClippedVisual *This, DWORD a0, LPDIRECT3DRMFRAME3 a1, LPD3DVECTOR a2, LPD3DVECTOR a3, DWORD a4) {
  rm_frame *x1 = (rm_frame *)rm_from(a1, RM_KIND_FRAME);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_clip_SetPlane(RM_SELF(This, rm_clip, if1), a0, x1, a2, a3, a4);
}

/* IDirect3DRMProgressiveMesh::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_QueryInterface(IDirect3DRMProgressiveMesh *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMProgressiveMesh::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_AddRef(IDirect3DRMProgressiveMesh *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_pmesh, if1)->hdr);
}

/* IDirect3DRMProgressiveMesh::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_Release(IDirect3DRMProgressiveMesh *This) {
  return rm_obj_Release(&RM_SELF(This, rm_pmesh, if1)->hdr);
}

/* IDirect3DRMProgressiveMesh::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_Clone(IDirect3DRMProgressiveMesh *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1, a2);
}

/* IDirect3DRMProgressiveMesh::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_AddDestroyCallback(IDirect3DRMProgressiveMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMProgressiveMesh::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_DeleteDestroyCallback(IDirect3DRMProgressiveMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMProgressiveMesh::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetAppData(IDirect3DRMProgressiveMesh *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_pmesh, if1)->hdr, a0);
}

/* IDirect3DRMProgressiveMesh::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetAppData(IDirect3DRMProgressiveMesh *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_pmesh, if1)->hdr);
}

/* IDirect3DRMProgressiveMesh::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetName(IDirect3DRMProgressiveMesh *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_pmesh, if1)->hdr, a0);
}

/* IDirect3DRMProgressiveMesh::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetName(IDirect3DRMProgressiveMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMProgressiveMesh::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetClassName(IDirect3DRMProgressiveMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_pmesh, if1)->hdr, a0, a1);
}

/* IDirect3DRMProgressiveMesh::Load. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_Load(IDirect3DRMProgressiveMesh *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  return rm_pmesh_Load(RM_SELF(This, rm_pmesh, if1), a0, a1, a2, a3, a4);
}

/* IDirect3DRMProgressiveMesh::GetLoadStatus. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetLoadStatus(IDirect3DRMProgressiveMesh *This, LPD3DRMPMESHLOADSTATUS a0) {
  return rm_pmesh_GetLoadStatus(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::SetMinRenderDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetMinRenderDetail(IDirect3DRMProgressiveMesh *This, D3DVALUE a0) {
  return rm_pmesh_SetMinRenderDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::Abort. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_Abort(IDirect3DRMProgressiveMesh *This, DWORD a0) {
  return rm_pmesh_Abort(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::GetFaceDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetFaceDetail(IDirect3DRMProgressiveMesh *This, LPDWORD a0) {
  return rm_pmesh_GetFaceDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::GetVertexDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetVertexDetail(IDirect3DRMProgressiveMesh *This, LPDWORD a0) {
  return rm_pmesh_GetVertexDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::SetFaceDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetFaceDetail(IDirect3DRMProgressiveMesh *This, DWORD a0) {
  return rm_pmesh_SetFaceDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::SetVertexDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetVertexDetail(IDirect3DRMProgressiveMesh *This, DWORD a0) {
  return rm_pmesh_SetVertexDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::GetFaceDetailRange. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetFaceDetailRange(IDirect3DRMProgressiveMesh *This, LPDWORD a0, LPDWORD a1) {
  return rm_pmesh_GetFaceDetailRange(RM_SELF(This, rm_pmesh, if1), a0, a1);
}

/* IDirect3DRMProgressiveMesh::GetVertexDetailRange. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetVertexDetailRange(IDirect3DRMProgressiveMesh *This, LPDWORD a0, LPDWORD a1) {
  return rm_pmesh_GetVertexDetailRange(RM_SELF(This, rm_pmesh, if1), a0, a1);
}

/* IDirect3DRMProgressiveMesh::GetDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetDetail(IDirect3DRMProgressiveMesh *This, D3DVALUE FAR * a0) {
  return rm_pmesh_GetDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::SetDetail. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetDetail(IDirect3DRMProgressiveMesh *This, D3DVALUE a0) {
  return rm_pmesh_SetDetail(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::RegisterEvents. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_RegisterEvents(IDirect3DRMProgressiveMesh *This, HANDLE a0, DWORD a1, DWORD a2) {
  return rm_pmesh_RegisterEvents(RM_SELF(This, rm_pmesh, if1), a0, a1, a2);
}

/* IDirect3DRMProgressiveMesh::CreateMesh. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_CreateMesh(IDirect3DRMProgressiveMesh *This, LPDIRECT3DRMMESH FAR * a0) {
  rm_mesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_pmesh_CreateMesh(RM_SELF(This, rm_pmesh, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMProgressiveMesh::Duplicate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_Duplicate(IDirect3DRMProgressiveMesh *This, LPDIRECT3DRMPROGRESSIVEMESH FAR * a0) {
  rm_pmesh *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_pmesh_Duplicate(RM_SELF(This, rm_pmesh, if1), &x0);
  *a0 = x0 ? &x0->if1 : NULL;
  return r;
}

/* IDirect3DRMProgressiveMesh::GetBox. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetBox(IDirect3DRMProgressiveMesh *This, LPD3DRMBOX a0) {
  return rm_pmesh_GetBox(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::SetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_SetQuality(IDirect3DRMProgressiveMesh *This, D3DRMRENDERQUALITY a0) {
  return rm_pmesh_SetQuality(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMProgressiveMesh::GetQuality. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMProgressiveMesh_GetQuality(IDirect3DRMProgressiveMesh *This, LPD3DRMRENDERQUALITY a0) {
  return rm_pmesh_GetQuality(RM_SELF(This, rm_pmesh, if1), a0);
}

/* IDirect3DRMInterpolator::QueryInterface. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_QueryInterface(IDirect3DRMInterpolator *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1);
}

/* IDirect3DRMInterpolator::AddRef. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMInterpolator_AddRef(IDirect3DRMInterpolator *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ifi)->hdr);
}

/* IDirect3DRMInterpolator::Release. */
static ULONG STDMETHODCALLTYPE t_IDirect3DRMInterpolator_Release(IDirect3DRMInterpolator *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ifi)->hdr);
}

/* IDirect3DRMInterpolator::Clone. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_Clone(IDirect3DRMInterpolator *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1, a2);
}

/* IDirect3DRMInterpolator::AddDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_AddDestroyCallback(IDirect3DRMInterpolator *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1);
}

/* IDirect3DRMInterpolator::DeleteDestroyCallback. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_DeleteDestroyCallback(IDirect3DRMInterpolator *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1);
}

/* IDirect3DRMInterpolator::SetAppData. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_SetAppData(IDirect3DRMInterpolator *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ifi)->hdr, a0);
}

/* IDirect3DRMInterpolator::GetAppData. */
static DWORD STDMETHODCALLTYPE t_IDirect3DRMInterpolator_GetAppData(IDirect3DRMInterpolator *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ifi)->hdr);
}

/* IDirect3DRMInterpolator::SetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_SetName(IDirect3DRMInterpolator *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ifi)->hdr, a0);
}

/* IDirect3DRMInterpolator::GetName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_GetName(IDirect3DRMInterpolator *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1);
}

/* IDirect3DRMInterpolator::GetClassName. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_GetClassName(IDirect3DRMInterpolator *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ifi)->hdr, a0, a1);
}

/* IDirect3DRMInterpolator::AttachObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_AttachObject(IDirect3DRMInterpolator *This, LPDIRECT3DRMOBJECT a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_AttachObject(RM_SELF(This, rm_ik, ifi), x0);
}

/* IDirect3DRMInterpolator::GetAttachedObjects. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_GetAttachedObjects(IDirect3DRMInterpolator *This, LPDIRECT3DRMOBJECTARRAY FAR * a0) {
  rm_array *x0 = NULL;
  if (!a0)
    return D3DRMERR_BADVALUE;
  HRESULT r = rm_ik_GetAttachedObjects(RM_SELF(This, rm_ik, ifi), &x0);
  *a0 = (LPDIRECT3DRMOBJECTARRAY)(x0 ? (void *)&x0->iface : NULL);
  return r;
}

/* IDirect3DRMInterpolator::DetachObject. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_DetachObject(IDirect3DRMInterpolator *This, LPDIRECT3DRMOBJECT a0) {
  rm_obj *x0 = (rm_obj *)rm_from(a0, RM_KIND_OBJ);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_DetachObject(RM_SELF(This, rm_ik, ifi), x0);
}

/* IDirect3DRMInterpolator::SetIndex. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_SetIndex(IDirect3DRMInterpolator *This, D3DVALUE a0) {
  return rm_ik_SetIndex(RM_SELF(This, rm_ik, ifi), a0);
}

/* IDirect3DRMInterpolator::GetIndex. */
static D3DVALUE STDMETHODCALLTYPE t_IDirect3DRMInterpolator_GetIndex(IDirect3DRMInterpolator *This) {
  return rm_ik_GetIndex(RM_SELF(This, rm_ik, ifi));
}

/* IDirect3DRMInterpolator::Interpolate. */
static HRESULT STDMETHODCALLTYPE t_IDirect3DRMInterpolator_Interpolate(IDirect3DRMInterpolator *This, D3DVALUE a0, LPDIRECT3DRMOBJECT a1, D3DRMINTERPOLATIONOPTIONS a2) {
  rm_obj *x1 = (rm_obj *)rm_from(a1, RM_KIND_OBJ);
  if (a1 && !x1)
    return D3DRMERR_BADOBJECT;
  return rm_ik_Interpolate(RM_SELF(This, rm_ik, ifi), a0, x1, a2);
}

/* IDirect3DRMViewport::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_QueryInterface(IDirect3DRMViewport *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMViewport_AddRef(IDirect3DRMViewport *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMViewport::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMViewport_Release(IDirect3DRMViewport *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMViewport::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Clone(IDirect3DRMViewport *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMViewport::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_AddDestroyCallback(IDirect3DRMViewport *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_DeleteDestroyCallback(IDirect3DRMViewport *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetAppData(IDirect3DRMViewport *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMViewport::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport_GetAppData(IDirect3DRMViewport *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMViewport::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetName(IDirect3DRMViewport *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMViewport::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetName(IDirect3DRMViewport *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetClassName(IDirect3DRMViewport *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMViewport::Init of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Init(IDirect3DRMViewport *This, LPDIRECT3DRMDEVICE a0, LPDIRECT3DRMFRAME a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::Clear of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Clear(IDirect3DRMViewport *This) {
  (void)This;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::Render of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Render(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::SetFront of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetFront(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_ik_SetFront(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMViewport::SetBack of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetBack(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_ik_SetBack(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMViewport::SetField of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetField(IDirect3DRMViewport *This, D3DVALUE a0) {
  return rm_ik_SetField(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMViewport::SetUniformScaling of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetUniformScaling(IDirect3DRMViewport *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::SetCamera of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetCamera(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::SetProjection of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetProjection(IDirect3DRMViewport *This, D3DRMPROJECTIONTYPE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::Transform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Transform(IDirect3DRMViewport *This, D3DRMVECTOR4D FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::InverseTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_InverseTransform(IDirect3DRMViewport *This, D3DVECTOR FAR * a0, D3DRMVECTOR4D FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::Configure of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Configure(IDirect3DRMViewport *This, LONG a0, LONG a1, DWORD a2, DWORD a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::ForceUpdate of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_ForceUpdate(IDirect3DRMViewport *This, DWORD a0, DWORD a1, DWORD a2, DWORD a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::SetPlane of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_SetPlane(IDirect3DRMViewport *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_ik_SetPlane(RM_SELF(This, rm_ik, ik1), a0, a1, a2, a3);
}

/* IDirect3DRMViewport::GetCamera of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetCamera(IDirect3DRMViewport *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::GetDevice of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetDevice(IDirect3DRMViewport *This, LPDIRECT3DRMDEVICE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::GetPlane of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetPlane(IDirect3DRMViewport *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2, D3DVALUE FAR * a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::Pick of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_Pick(IDirect3DRMViewport *This, LONG a0, LONG a1, LPDIRECT3DRMPICKEDARRAY FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport::GetUniformScaling of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMViewport_GetUniformScaling(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetX of an interpolator: not a key. */
static LONG STDMETHODCALLTYPE k_IDirect3DRMViewport_GetX(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetY of an interpolator: not a key. */
static LONG STDMETHODCALLTYPE k_IDirect3DRMViewport_GetY(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetWidth of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport_GetWidth(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetHeight of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport_GetHeight(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetField of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport_GetField(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetBack of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport_GetBack(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetFront of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport_GetFront(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetProjection of an interpolator: not a key. */
static D3DRMPROJECTIONTYPE STDMETHODCALLTYPE k_IDirect3DRMViewport_GetProjection(IDirect3DRMViewport *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport::GetDirect3DViewport of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport_GetDirect3DViewport(IDirect3DRMViewport *This, LPDIRECT3DVIEWPORT FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_QueryInterface(IDirect3DRMViewport2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMViewport2_AddRef(IDirect3DRMViewport2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMViewport2::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMViewport2_Release(IDirect3DRMViewport2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMViewport2::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Clone(IDirect3DRMViewport2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1, a2);
}

/* IDirect3DRMViewport2::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_AddDestroyCallback(IDirect3DRMViewport2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_DeleteDestroyCallback(IDirect3DRMViewport2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetAppData(IDirect3DRMViewport2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMViewport2::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetAppData(IDirect3DRMViewport2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMViewport2::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetName(IDirect3DRMViewport2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMViewport2::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetName(IDirect3DRMViewport2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetClassName(IDirect3DRMViewport2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMViewport2::Init of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Init(IDirect3DRMViewport2 *This, LPDIRECT3DRMDEVICE3 a0, LPDIRECT3DRMFRAME3 a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::Clear of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Clear(IDirect3DRMViewport2 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::Render of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Render(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::SetFront of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetFront(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_ik_SetFront(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMViewport2::SetBack of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetBack(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_ik_SetBack(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMViewport2::SetField of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetField(IDirect3DRMViewport2 *This, D3DVALUE a0) {
  return rm_ik_SetField(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMViewport2::SetUniformScaling of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetUniformScaling(IDirect3DRMViewport2 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::SetCamera of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetCamera(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::SetProjection of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetProjection(IDirect3DRMViewport2 *This, D3DRMPROJECTIONTYPE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::Transform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Transform(IDirect3DRMViewport2 *This, D3DRMVECTOR4D FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::InverseTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_InverseTransform(IDirect3DRMViewport2 *This, D3DVECTOR FAR * a0, D3DRMVECTOR4D FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::Configure of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Configure(IDirect3DRMViewport2 *This, LONG a0, LONG a1, DWORD a2, DWORD a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::ForceUpdate of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_ForceUpdate(IDirect3DRMViewport2 *This, DWORD a0, DWORD a1, DWORD a2, DWORD a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::SetPlane of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_SetPlane(IDirect3DRMViewport2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_ik_SetPlane(RM_SELF(This, rm_ik, ik2), a0, a1, a2, a3);
}

/* IDirect3DRMViewport2::GetCamera of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetCamera(IDirect3DRMViewport2 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::GetDevice of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetDevice(IDirect3DRMViewport2 *This, LPDIRECT3DRMDEVICE3 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::GetPlane of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetPlane(IDirect3DRMViewport2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2, D3DVALUE FAR * a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::Pick of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_Pick(IDirect3DRMViewport2 *This, LONG a0, LONG a1, LPDIRECT3DRMPICKEDARRAY FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMViewport2::GetUniformScaling of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetUniformScaling(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetX of an interpolator: not a key. */
static LONG STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetX(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetY of an interpolator: not a key. */
static LONG STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetY(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetWidth of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetWidth(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetHeight of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetHeight(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetField of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetField(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetBack of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetBack(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetFront of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetFront(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetProjection of an interpolator: not a key. */
static D3DRMPROJECTIONTYPE STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetProjection(IDirect3DRMViewport2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMViewport2::GetDirect3DViewport of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMViewport2_GetDirect3DViewport(IDirect3DRMViewport2 *This, LPDIRECT3DVIEWPORT FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_QueryInterface(IDirect3DRMFrame *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame_AddRef(IDirect3DRMFrame *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMFrame::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame_Release(IDirect3DRMFrame *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMFrame::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_Clone(IDirect3DRMFrame *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddDestroyCallback(IDirect3DRMFrame *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_DeleteDestroyCallback(IDirect3DRMFrame *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetAppData(IDirect3DRMFrame *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMFrame::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMFrame_GetAppData(IDirect3DRMFrame *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMFrame::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetName(IDirect3DRMFrame *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMFrame::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetName(IDirect3DRMFrame *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetClassName(IDirect3DRMFrame *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMFrame::AddChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddChild(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddLight(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddMoveCallback(IDirect3DRMFrame *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddTransform(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddTranslation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddTranslation(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddScale(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddRotation(IDirect3DRMFrame *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::AddVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_AddVisual(IDirect3DRMFrame *This, LPDIRECT3DRMVISUAL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetChildren of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetChildren(IDirect3DRMFrame *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame_GetColor(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetLights of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetLights(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetMaterialMode of an interpolator: not a key. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE k_IDirect3DRMFrame_GetMaterialMode(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetParent of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetParent(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetPosition of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetPosition(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetRotation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetScene of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetScene(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetSortMode of an interpolator: not a key. */
static D3DRMSORTMODE STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSortMode(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetTexture(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetTransform(IDirect3DRMFrame *This, D3DRMMATRIX4D a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetVelocity of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetVelocity(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, BOOL a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetOrientation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetOrientation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetVisuals of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetVisuals(IDirect3DRMFrame *This, LPDIRECT3DRMVISUALARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetTextureTopology of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetTextureTopology(IDirect3DRMFrame *This, BOOL FAR * a0, BOOL FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::InverseTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_InverseTransform(IDirect3DRMFrame *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::Load of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_Load(IDirect3DRMFrame *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::LookAt of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_LookAt(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME a1, D3DRMFRAMECONSTRAINT a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::Move of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_Move(IDirect3DRMFrame *This, D3DVALUE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::DeleteChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_DeleteChild(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::DeleteLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_DeleteLight(IDirect3DRMFrame *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::DeleteMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_DeleteMoveCallback(IDirect3DRMFrame *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::DeleteVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_DeleteVisual(IDirect3DRMFrame *This, LPDIRECT3DRMVISUAL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetSceneBackground of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneBackground(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneBackgroundDepth(IDirect3DRMFrame *This, LPDIRECTDRAWSURFACE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::GetSceneFogColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneFogColor(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetSceneFogEnable of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneFogEnable(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetSceneFogMode of an interpolator: not a key. */
static D3DRMFOGMODE STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneFogMode(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::GetSceneFogParams of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_GetSceneFogParams(IDirect3DRMFrame *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetSceneBackground of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneBackground(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_ik_SetSceneBackground(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMFrame::SetSceneBackgroundRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneBackgroundRGB(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneBackgroundRGB(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMFrame::SetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneBackgroundDepth(IDirect3DRMFrame *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetSceneBackgroundImage of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneBackgroundImage(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetSceneFogEnable of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneFogEnable(IDirect3DRMFrame *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetSceneFogColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneFogColor(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_ik_SetSceneFogColor(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMFrame::SetSceneFogMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneFogMode(IDirect3DRMFrame *This, D3DRMFOGMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetSceneFogParams of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSceneFogParams(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneFogParams(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMFrame::SetColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetColor(IDirect3DRMFrame *This, D3DCOLOR a0) {
  return rm_ik_SetColor(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMFrame::SetColorRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetColorRGB(IDirect3DRMFrame *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetColorRGB(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMFrame::GetZbufferMode of an interpolator: not a key. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE k_IDirect3DRMFrame_GetZbufferMode(IDirect3DRMFrame *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame::SetMaterialMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetMaterialMode(IDirect3DRMFrame *This, D3DRMMATERIALMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetOrientation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetOrientation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetOrientation(RM_SELF(This, rm_ik, ik1), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame::SetPosition of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetPosition(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetPosition(RM_SELF(This, rm_ik, ik1), x0, a1, a2, a3);
}

/* IDirect3DRMFrame::SetRotation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetRotation(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetRotation(RM_SELF(This, rm_ik, ik1), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::SetSortMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetSortMode(IDirect3DRMFrame *This, D3DRMSORTMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetTexture(IDirect3DRMFrame *This, LPDIRECT3DRMTEXTURE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetTextureTopology of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetTextureTopology(IDirect3DRMFrame *This, BOOL a0, BOOL a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::SetVelocity of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetVelocity(IDirect3DRMFrame *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetVelocity(RM_SELF(This, rm_ik, ik1), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame::SetZbufferMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_SetZbufferMode(IDirect3DRMFrame *This, D3DRMZBUFFERMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame::Transform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame_Transform(IDirect3DRMFrame *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_QueryInterface(IDirect3DRMFrame2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddRef(IDirect3DRMFrame2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMFrame2::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame2_Release(IDirect3DRMFrame2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMFrame2::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_Clone(IDirect3DRMFrame2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame2::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddDestroyCallback(IDirect3DRMFrame2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_DeleteDestroyCallback(IDirect3DRMFrame2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetAppData(IDirect3DRMFrame2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMFrame2::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetAppData(IDirect3DRMFrame2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMFrame2::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetName(IDirect3DRMFrame2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMFrame2::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetName(IDirect3DRMFrame2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetClassName(IDirect3DRMFrame2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMFrame2::AddChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddChild(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddLight(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddMoveCallback(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddTransform(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddTranslation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddTranslation(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddScale(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddRotation(IDirect3DRMFrame2 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddVisual(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUAL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetChildren of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetChildren(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetColor(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetLights of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetLights(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetMaterialMode of an interpolator: not a key. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetMaterialMode(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetParent of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetParent(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetPosition of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetPosition(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetRotation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetScene of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetScene(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetSortMode of an interpolator: not a key. */
static D3DRMSORTMODE STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSortMode(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetTexture(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetTransform(IDirect3DRMFrame2 *This, D3DRMMATRIX4D a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetVelocity of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetVelocity(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, BOOL a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetOrientation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetOrientation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetVisuals of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetVisuals(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUALARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetTextureTopology of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetTextureTopology(IDirect3DRMFrame2 *This, BOOL FAR * a0, BOOL FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::InverseTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_InverseTransform(IDirect3DRMFrame2 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::Load of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_Load(IDirect3DRMFrame2 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURECALLBACK a3, LPVOID a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::LookAt of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_LookAt(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPDIRECT3DRMFRAME a1, D3DRMFRAMECONSTRAINT a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::Move of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_Move(IDirect3DRMFrame2 *This, D3DVALUE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::DeleteChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_DeleteChild(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::DeleteLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_DeleteLight(IDirect3DRMFrame2 *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::DeleteMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_DeleteMoveCallback(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::DeleteVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_DeleteVisual(IDirect3DRMFrame2 *This, LPDIRECT3DRMVISUAL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetSceneBackground of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneBackground(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneBackgroundDepth(IDirect3DRMFrame2 *This, LPDIRECTDRAWSURFACE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetSceneFogColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneFogColor(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetSceneFogEnable of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneFogEnable(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetSceneFogMode of an interpolator: not a key. */
static D3DRMFOGMODE STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneFogMode(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetSceneFogParams of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetSceneFogParams(IDirect3DRMFrame2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetSceneBackground of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneBackground(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_ik_SetSceneBackground(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMFrame2::SetSceneBackgroundRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneBackgroundRGB(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneBackgroundRGB(RM_SELF(This, rm_ik, ik2), a0, a1, a2);
}

/* IDirect3DRMFrame2::SetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneBackgroundDepth(IDirect3DRMFrame2 *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetSceneBackgroundImage of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneBackgroundImage(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetSceneFogEnable of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneFogEnable(IDirect3DRMFrame2 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetSceneFogColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneFogColor(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_ik_SetSceneFogColor(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMFrame2::SetSceneFogMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneFogMode(IDirect3DRMFrame2 *This, D3DRMFOGMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetSceneFogParams of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSceneFogParams(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneFogParams(RM_SELF(This, rm_ik, ik2), a0, a1, a2);
}

/* IDirect3DRMFrame2::SetColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetColor(IDirect3DRMFrame2 *This, D3DCOLOR a0) {
  return rm_ik_SetColor(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMFrame2::SetColorRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetColorRGB(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetColorRGB(RM_SELF(This, rm_ik, ik2), a0, a1, a2);
}

/* IDirect3DRMFrame2::GetZbufferMode of an interpolator: not a key. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetZbufferMode(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::SetMaterialMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetMaterialMode(IDirect3DRMFrame2 *This, D3DRMMATERIALMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetOrientation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetOrientation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetOrientation(RM_SELF(This, rm_ik, ik2), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame2::SetPosition of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetPosition(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetPosition(RM_SELF(This, rm_ik, ik2), x0, a1, a2, a3);
}

/* IDirect3DRMFrame2::SetRotation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetRotation(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetRotation(RM_SELF(This, rm_ik, ik2), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::SetSortMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetSortMode(IDirect3DRMFrame2 *This, D3DRMSORTMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetTexture(IDirect3DRMFrame2 *This, LPDIRECT3DRMTEXTURE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetTextureTopology of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetTextureTopology(IDirect3DRMFrame2 *This, BOOL a0, BOOL a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetVelocity of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetVelocity(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetVelocity(RM_SELF(This, rm_ik, ik2), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame2::SetZbufferMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetZbufferMode(IDirect3DRMFrame2 *This, D3DRMZBUFFERMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::Transform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_Transform(IDirect3DRMFrame2 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::AddMoveCallback2 of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_AddMoveCallback2(IDirect3DRMFrame2 *This, D3DRMFRAMEMOVECALLBACK a0, LPVOID a1, DWORD a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetBoxEnable of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetBoxEnable(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetAxes(IDirect3DRMFrame2 *This, LPD3DVECTOR a0, LPD3DVECTOR a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetMaterial(IDirect3DRMFrame2 *This, LPDIRECT3DRMMATERIAL FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::GetInheritAxes of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetInheritAxes(IDirect3DRMFrame2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame2::GetHierarchyBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_GetHierarchyBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetBox(IDirect3DRMFrame2 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetBoxEnable of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetBoxEnable(IDirect3DRMFrame2 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetAxes(IDirect3DRMFrame2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetInheritAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetInheritAxes(IDirect3DRMFrame2 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetMaterial(IDirect3DRMFrame2 *This, LPDIRECT3DRMMATERIAL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::SetQuaternion of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_SetQuaternion(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, D3DRMQUATERNION FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetQuaternion(RM_SELF(This, rm_ik, ik2), x0, a1);
}

/* IDirect3DRMFrame2::RayPick of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_RayPick(IDirect3DRMFrame2 *This, LPDIRECT3DRMFRAME a0, LPD3DRMRAY a1, DWORD a2, LPDIRECT3DRMPICKED2ARRAY FAR * a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame2::Save of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame2_Save(IDirect3DRMFrame2 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_QueryInterface(IDirect3DRMFrame3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddRef(IDirect3DRMFrame3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMFrame3::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMFrame3_Release(IDirect3DRMFrame3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMFrame3::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_Clone(IDirect3DRMFrame3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1, a2);
}

/* IDirect3DRMFrame3::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddDestroyCallback(IDirect3DRMFrame3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_DeleteDestroyCallback(IDirect3DRMFrame3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetAppData(IDirect3DRMFrame3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik3)->hdr, a0);
}

/* IDirect3DRMFrame3::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetAppData(IDirect3DRMFrame3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMFrame3::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetName(IDirect3DRMFrame3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik3)->hdr, a0);
}

/* IDirect3DRMFrame3::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetName(IDirect3DRMFrame3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetClassName(IDirect3DRMFrame3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMFrame3::AddChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddChild(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddLight(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddMoveCallback(IDirect3DRMFrame3 *This, D3DRMFRAME3MOVECALLBACK a0, LPVOID a1, DWORD a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddTransform(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DRMMATRIX4D a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddTranslation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddTranslation(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddScale(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddRotation(IDirect3DRMFrame3 *This, D3DRMCOMBINETYPE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::AddVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_AddVisual(IDirect3DRMFrame3 *This, LPUNKNOWN a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetChildren of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetChildren(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAMEARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetColor(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetLights of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetLights(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHTARRAY FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetMaterialMode of an interpolator: not a key. */
static D3DRMMATERIALMODE STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetMaterialMode(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetParent of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetParent(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetPosition of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetPosition(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetRotation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetRotation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, LPD3DVALUE a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetScene of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetScene(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetSortMode of an interpolator: not a key. */
static D3DRMSORTMODE STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSortMode(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetTexture(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetTransform(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DRMMATRIX4D a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetVelocity of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetVelocity(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, BOOL a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetOrientation of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetOrientation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DVECTOR a1, LPD3DVECTOR a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetVisuals of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetVisuals(IDirect3DRMFrame3 *This, LPDWORD a0, LPUNKNOWN FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::InverseTransform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_InverseTransform(IDirect3DRMFrame3 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::Load of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_Load(IDirect3DRMFrame3 *This, LPVOID a0, LPVOID a1, D3DRMLOADOPTIONS a2, D3DRMLOADTEXTURE3CALLBACK a3, LPVOID a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::LookAt of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_LookAt(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPDIRECT3DRMFRAME3 a1, D3DRMFRAMECONSTRAINT a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::Move of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_Move(IDirect3DRMFrame3 *This, D3DVALUE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::DeleteChild of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_DeleteChild(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::DeleteLight of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_DeleteLight(IDirect3DRMFrame3 *This, LPDIRECT3DRMLIGHT a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::DeleteMoveCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_DeleteMoveCallback(IDirect3DRMFrame3 *This, D3DRMFRAME3MOVECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::DeleteVisual of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_DeleteVisual(IDirect3DRMFrame3 *This, LPUNKNOWN a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetSceneBackground of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneBackground(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneBackgroundDepth(IDirect3DRMFrame3 *This, LPDIRECTDRAWSURFACE FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetSceneFogColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneFogColor(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetSceneFogEnable of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneFogEnable(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetSceneFogMode of an interpolator: not a key. */
static D3DRMFOGMODE STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneFogMode(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetSceneFogParams of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneFogParams(IDirect3DRMFrame3 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneBackground of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneBackground(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_ik_SetSceneBackground(RM_SELF(This, rm_ik, ik3), a0);
}

/* IDirect3DRMFrame3::SetSceneBackgroundRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneBackgroundRGB(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneBackgroundRGB(RM_SELF(This, rm_ik, ik3), a0, a1, a2);
}

/* IDirect3DRMFrame3::SetSceneBackgroundDepth of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneBackgroundDepth(IDirect3DRMFrame3 *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneBackgroundImage of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneBackgroundImage(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneFogEnable of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneFogEnable(IDirect3DRMFrame3 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneFogColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneFogColor(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_ik_SetSceneFogColor(RM_SELF(This, rm_ik, ik3), a0);
}

/* IDirect3DRMFrame3::SetSceneFogMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneFogMode(IDirect3DRMFrame3 *This, D3DRMFOGMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneFogParams of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneFogParams(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSceneFogParams(RM_SELF(This, rm_ik, ik3), a0, a1, a2);
}

/* IDirect3DRMFrame3::SetColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetColor(IDirect3DRMFrame3 *This, D3DCOLOR a0) {
  return rm_ik_SetColor(RM_SELF(This, rm_ik, ik3), a0);
}

/* IDirect3DRMFrame3::SetColorRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetColorRGB(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetColorRGB(RM_SELF(This, rm_ik, ik3), a0, a1, a2);
}

/* IDirect3DRMFrame3::GetZbufferMode of an interpolator: not a key. */
static D3DRMZBUFFERMODE STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetZbufferMode(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::SetMaterialMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetMaterialMode(IDirect3DRMFrame3 *This, D3DRMMATERIALMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetOrientation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetOrientation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5, D3DVALUE a6) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetOrientation(RM_SELF(This, rm_ik, ik3), x0, a1, a2, a3, a4, a5, a6);
}

/* IDirect3DRMFrame3::SetPosition of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetPosition(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetPosition(RM_SELF(This, rm_ik, ik3), x0, a1, a2, a3);
}

/* IDirect3DRMFrame3::SetRotation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetRotation(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetRotation(RM_SELF(This, rm_ik, ik3), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::SetSortMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSortMode(IDirect3DRMFrame3 *This, D3DRMSORTMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetTexture(IDirect3DRMFrame3 *This, LPDIRECT3DRMTEXTURE3 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetVelocity of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetVelocity(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, BOOL a4) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetVelocity(RM_SELF(This, rm_ik, ik3), x0, a1, a2, a3, a4);
}

/* IDirect3DRMFrame3::SetZbufferMode of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetZbufferMode(IDirect3DRMFrame3 *This, D3DRMZBUFFERMODE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::Transform of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_Transform(IDirect3DRMFrame3 *This, D3DVECTOR FAR * a0, D3DVECTOR FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetBoxEnable of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetBoxEnable(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetAxes(IDirect3DRMFrame3 *This, LPD3DVECTOR a0, LPD3DVECTOR a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetMaterial(IDirect3DRMFrame3 *This, LPDIRECT3DRMMATERIAL2 FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetInheritAxes of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetInheritAxes(IDirect3DRMFrame3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMFrame3::GetHierarchyBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetHierarchyBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetBox(IDirect3DRMFrame3 *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetBoxEnable of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetBoxEnable(IDirect3DRMFrame3 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetAxes(IDirect3DRMFrame3 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3, D3DVALUE a4, D3DVALUE a5) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetInheritAxes of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetInheritAxes(IDirect3DRMFrame3 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetMaterial(IDirect3DRMFrame3 *This, LPDIRECT3DRMMATERIAL2 a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetQuaternion of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetQuaternion(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, D3DRMQUATERNION FAR * a1) {
  rm_frame *x0 = (rm_frame *)rm_from(a0, RM_KIND_FRAME);
  if (a0 && !x0)
    return D3DRMERR_BADOBJECT;
  return rm_ik_SetQuaternion(RM_SELF(This, rm_ik, ik3), x0, a1);
}

/* IDirect3DRMFrame3::RayPick of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_RayPick(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, LPD3DRMRAY a1, DWORD a2, LPDIRECT3DRMPICKED2ARRAY FAR * a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::Save of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_Save(IDirect3DRMFrame3 *This, LPCSTR a0, D3DRMXOFFORMAT a1, D3DRMSAVEOPTIONS a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::TransformVectors of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_TransformVectors(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, DWORD a1, LPD3DVECTOR a2, LPD3DVECTOR a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::InverseTransformVectors of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_InverseTransformVectors(IDirect3DRMFrame3 *This, LPDIRECT3DRMFRAME3 a0, DWORD a1, LPD3DVECTOR a2, LPD3DVECTOR a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetTraversalOptions of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetTraversalOptions(IDirect3DRMFrame3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetTraversalOptions of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetTraversalOptions(IDirect3DRMFrame3 *This, LPDWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetSceneFogMethod of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetSceneFogMethod(IDirect3DRMFrame3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetSceneFogMethod of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetSceneFogMethod(IDirect3DRMFrame3 *This, LPDWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::SetMaterialOverride of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_SetMaterialOverride(IDirect3DRMFrame3 *This, LPD3DRMMATERIALOVERRIDE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMFrame3::GetMaterialOverride of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMFrame3_GetMaterialOverride(IDirect3DRMFrame3 *This, LPD3DRMMATERIALOVERRIDE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_QueryInterface(IDirect3DRMMesh *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMesh_AddRef(IDirect3DRMMesh *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMesh::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMesh_Release(IDirect3DRMMesh *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMesh::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_Clone(IDirect3DRMMesh *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMMesh::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_AddDestroyCallback(IDirect3DRMMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_DeleteDestroyCallback(IDirect3DRMMesh *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetAppData(IDirect3DRMMesh *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMMesh::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMMesh_GetAppData(IDirect3DRMMesh *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMesh::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetName(IDirect3DRMMesh *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMMesh::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetName(IDirect3DRMMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetClassName(IDirect3DRMMesh *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMesh::Scale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_Scale(IDirect3DRMMesh *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::Translate of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_Translate(IDirect3DRMMesh *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_Translate(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMMesh::GetBox of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetBox(IDirect3DRMMesh *This, LPD3DRMBOX a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::AddGroup of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_AddGroup(IDirect3DRMMesh *This, unsigned a0, unsigned a1, unsigned a2, unsigned FAR * a3, D3DRMGROUPINDEX FAR * a4) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::SetVertices of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetVertices(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, unsigned a1, unsigned a2, D3DRMVERTEX FAR * a3) {
  return rm_ik_SetVertices(RM_SELF(This, rm_ik, ik1), a0, a1, a2, a3);
}

/* IDirect3DRMMesh::SetGroupColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupColor(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DCOLOR a1) {
  return rm_ik_SetGroupColor(RM_SELF(This, rm_ik, ik1), a0, a1);
}

/* IDirect3DRMMesh::SetGroupColorRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupColorRGB(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DVALUE a1, D3DVALUE a2, D3DVALUE a3) {
  return rm_ik_SetGroupColorRGB(RM_SELF(This, rm_ik, ik1), a0, a1, a2, a3);
}

/* IDirect3DRMMesh::SetGroupMapping of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupMapping(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DRMMAPPING a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::SetGroupQuality of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupQuality(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, D3DRMRENDERQUALITY a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::SetGroupMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupMaterial(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMMATERIAL a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::SetGroupTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_SetGroupTexture(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMTEXTURE a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::GetGroupCount of an interpolator: not a key. */
static unsigned STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupCount(IDirect3DRMMesh *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMMesh::GetGroup of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroup(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, unsigned FAR * a1, unsigned FAR * a2, unsigned FAR * a3, DWORD FAR * a4, unsigned FAR * a5) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::GetVertices of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetVertices(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, DWORD a1, DWORD a2, D3DRMVERTEX FAR * a3) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::GetGroupColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupColor(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  (void)This;
  (void)a0;
  return 0;
}

/* IDirect3DRMMesh::GetGroupMapping of an interpolator: not a key. */
static D3DRMMAPPING STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupMapping(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  (void)This;
  (void)a0;
  return 0;
}

/* IDirect3DRMMesh::GetGroupQuality of an interpolator: not a key. */
static D3DRMRENDERQUALITY STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupQuality(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0) {
  (void)This;
  (void)a0;
  return 0;
}

/* IDirect3DRMMesh::GetGroupMaterial of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupMaterial(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMMATERIAL FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMesh::GetGroupTexture of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMesh_GetGroupTexture(IDirect3DRMMesh *This, D3DRMGROUPINDEX a0, LPDIRECT3DRMTEXTURE FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMLight::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_QueryInterface(IDirect3DRMLight *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMLight::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMLight_AddRef(IDirect3DRMLight *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMLight::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMLight_Release(IDirect3DRMLight *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMLight::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_Clone(IDirect3DRMLight *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMLight::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_AddDestroyCallback(IDirect3DRMLight *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMLight::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_DeleteDestroyCallback(IDirect3DRMLight *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMLight::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetAppData(IDirect3DRMLight *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMLight::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMLight_GetAppData(IDirect3DRMLight *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMLight::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetName(IDirect3DRMLight *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMLight::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_GetName(IDirect3DRMLight *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMLight::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_GetClassName(IDirect3DRMLight *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMLight::SetType of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetType(IDirect3DRMLight *This, D3DRMLIGHTTYPE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMLight::SetColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetColor(IDirect3DRMLight *This, D3DCOLOR a0) {
  return rm_ik_SetColor(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetColorRGB of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetColorRGB(IDirect3DRMLight *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetColorRGB(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMLight::SetRange of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetRange(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetRange(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetUmbra of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetUmbra(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetUmbra(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetPenumbra of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetPenumbra(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetPenumbra(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetConstantAttenuation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetConstantAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetConstantAttenuation(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetLinearAttenuation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetLinearAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetLinearAttenuation(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::SetQuadraticAttenuation of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetQuadraticAttenuation(IDirect3DRMLight *This, D3DVALUE a0) {
  return rm_ik_SetQuadraticAttenuation(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMLight::GetRange of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetRange(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetUmbra of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetUmbra(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetPenumbra of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetPenumbra(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetConstantAttenuation of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetConstantAttenuation(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetLinearAttenuation of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetLinearAttenuation(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetQuadraticAttenuation of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMLight_GetQuadraticAttenuation(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMLight_GetColor(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::GetType of an interpolator: not a key. */
static D3DRMLIGHTTYPE STDMETHODCALLTYPE k_IDirect3DRMLight_GetType(IDirect3DRMLight *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMLight::SetEnableFrame of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_SetEnableFrame(IDirect3DRMLight *This, LPDIRECT3DRMFRAME a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMLight::GetEnableFrame of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMLight_GetEnableFrame(IDirect3DRMLight *This, LPDIRECT3DRMFRAME FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_QueryInterface(IDirect3DRMMaterial *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMaterial_AddRef(IDirect3DRMMaterial *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMaterial::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMaterial_Release(IDirect3DRMMaterial *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMaterial::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_Clone(IDirect3DRMMaterial *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMMaterial::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_AddDestroyCallback(IDirect3DRMMaterial *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_DeleteDestroyCallback(IDirect3DRMMaterial *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_SetAppData(IDirect3DRMMaterial *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMMaterial::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetAppData(IDirect3DRMMaterial *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMMaterial::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_SetName(IDirect3DRMMaterial *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMMaterial::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetName(IDirect3DRMMaterial *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetClassName(IDirect3DRMMaterial *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMMaterial::SetPower of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_SetPower(IDirect3DRMMaterial *This, D3DVALUE a0) {
  return rm_ik_SetPower(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMMaterial::SetSpecular of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_SetSpecular(IDirect3DRMMaterial *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSpecular(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMMaterial::SetEmissive of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_SetEmissive(IDirect3DRMMaterial *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetEmissive(RM_SELF(This, rm_ik, ik1), a0, a1, a2);
}

/* IDirect3DRMMaterial::GetPower of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetPower(IDirect3DRMMaterial *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMMaterial::GetSpecular of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetSpecular(IDirect3DRMMaterial *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial::GetEmissive of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial_GetEmissive(IDirect3DRMMaterial *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial2::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_QueryInterface(IDirect3DRMMaterial2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMaterial2_AddRef(IDirect3DRMMaterial2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMMaterial2::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMMaterial2_Release(IDirect3DRMMaterial2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMMaterial2::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_Clone(IDirect3DRMMaterial2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1, a2);
}

/* IDirect3DRMMaterial2::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_AddDestroyCallback(IDirect3DRMMaterial2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_DeleteDestroyCallback(IDirect3DRMMaterial2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetAppData(IDirect3DRMMaterial2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMMaterial2::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetAppData(IDirect3DRMMaterial2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMMaterial2::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetName(IDirect3DRMMaterial2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMMaterial2::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetName(IDirect3DRMMaterial2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetClassName(IDirect3DRMMaterial2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMMaterial2::SetPower of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetPower(IDirect3DRMMaterial2 *This, D3DVALUE a0) {
  return rm_ik_SetPower(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMMaterial2::SetSpecular of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetSpecular(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetSpecular(RM_SELF(This, rm_ik, ik2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::SetEmissive of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetEmissive(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  return rm_ik_SetEmissive(RM_SELF(This, rm_ik, ik2), a0, a1, a2);
}

/* IDirect3DRMMaterial2::GetPower of an interpolator: not a key. */
static D3DVALUE STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetPower(IDirect3DRMMaterial2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMMaterial2::GetSpecular of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetSpecular(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial2::GetEmissive of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetEmissive(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial2::GetAmbient of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_GetAmbient(IDirect3DRMMaterial2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1, D3DVALUE FAR * a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMMaterial2::SetAmbient of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMMaterial2_SetAmbient(IDirect3DRMMaterial2 *This, D3DVALUE a0, D3DVALUE a1, D3DVALUE a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_QueryInterface(IDirect3DRMTexture *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture_AddRef(IDirect3DRMTexture *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMTexture::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture_Release(IDirect3DRMTexture *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMTexture::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_Clone(IDirect3DRMTexture *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_AddDestroyCallback(IDirect3DRMTexture *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_DeleteDestroyCallback(IDirect3DRMTexture *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetAppData(IDirect3DRMTexture *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMTexture::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture_GetAppData(IDirect3DRMTexture *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik1)->hdr);
}

/* IDirect3DRMTexture::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetName(IDirect3DRMTexture *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0);
}

/* IDirect3DRMTexture::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_GetName(IDirect3DRMTexture *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_GetClassName(IDirect3DRMTexture *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik1)->hdr, a0, a1);
}

/* IDirect3DRMTexture::InitFromFile of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_InitFromFile(IDirect3DRMTexture *This, const char FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::InitFromSurface of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_InitFromSurface(IDirect3DRMTexture *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::InitFromResource of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_InitFromResource(IDirect3DRMTexture *This, HRSRC a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::Changed of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_Changed(IDirect3DRMTexture *This, BOOL a0, BOOL a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::SetColors of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetColors(IDirect3DRMTexture *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::SetShades of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetShades(IDirect3DRMTexture *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::SetDecalSize of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetDecalSize(IDirect3DRMTexture *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_ik_SetDecalSize(RM_SELF(This, rm_ik, ik1), a0, a1);
}

/* IDirect3DRMTexture::SetDecalOrigin of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetDecalOrigin(IDirect3DRMTexture *This, LONG a0, LONG a1) {
  return rm_ik_SetDecalOrigin(RM_SELF(This, rm_ik, ik1), a0, a1);
}

/* IDirect3DRMTexture::SetDecalScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetDecalScale(IDirect3DRMTexture *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::SetDecalTransparency of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetDecalTransparency(IDirect3DRMTexture *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::SetDecalTransparentColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_SetDecalTransparentColor(IDirect3DRMTexture *This, D3DCOLOR a0) {
  return rm_ik_SetDecalTransparentColor(RM_SELF(This, rm_ik, ik1), a0);
}

/* IDirect3DRMTexture::GetDecalSize of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_GetDecalSize(IDirect3DRMTexture *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::GetDecalOrigin of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture_GetDecalOrigin(IDirect3DRMTexture *This, LONG FAR * a0, LONG FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture::GetImage of an interpolator: not a key. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE k_IDirect3DRMTexture_GetImage(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture::GetShades of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture_GetShades(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture::GetColors of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture_GetColors(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture::GetDecalScale of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture_GetDecalScale(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture::GetDecalTransparency of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMTexture_GetDecalTransparency(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture::GetDecalTransparentColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMTexture_GetDecalTransparentColor(IDirect3DRMTexture *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_QueryInterface(IDirect3DRMTexture2 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture2_AddRef(IDirect3DRMTexture2 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMTexture2::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture2_Release(IDirect3DRMTexture2 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMTexture2::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_Clone(IDirect3DRMTexture2 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture2::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_AddDestroyCallback(IDirect3DRMTexture2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_DeleteDestroyCallback(IDirect3DRMTexture2 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetAppData(IDirect3DRMTexture2 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMTexture2::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetAppData(IDirect3DRMTexture2 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik2)->hdr);
}

/* IDirect3DRMTexture2::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetName(IDirect3DRMTexture2 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0);
}

/* IDirect3DRMTexture2::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetName(IDirect3DRMTexture2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetClassName(IDirect3DRMTexture2 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik2)->hdr, a0, a1);
}

/* IDirect3DRMTexture2::InitFromFile of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_InitFromFile(IDirect3DRMTexture2 *This, const char FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::InitFromSurface of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_InitFromSurface(IDirect3DRMTexture2 *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::InitFromResource of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_InitFromResource(IDirect3DRMTexture2 *This, HRSRC a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::Changed of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_Changed(IDirect3DRMTexture2 *This, BOOL a0, BOOL a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::SetColors of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetColors(IDirect3DRMTexture2 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::SetShades of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetShades(IDirect3DRMTexture2 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::SetDecalSize of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetDecalSize(IDirect3DRMTexture2 *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_ik_SetDecalSize(RM_SELF(This, rm_ik, ik2), a0, a1);
}

/* IDirect3DRMTexture2::SetDecalOrigin of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetDecalOrigin(IDirect3DRMTexture2 *This, LONG a0, LONG a1) {
  return rm_ik_SetDecalOrigin(RM_SELF(This, rm_ik, ik2), a0, a1);
}

/* IDirect3DRMTexture2::SetDecalScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetDecalScale(IDirect3DRMTexture2 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::SetDecalTransparency of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetDecalTransparency(IDirect3DRMTexture2 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::SetDecalTransparentColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_SetDecalTransparentColor(IDirect3DRMTexture2 *This, D3DCOLOR a0) {
  return rm_ik_SetDecalTransparentColor(RM_SELF(This, rm_ik, ik2), a0);
}

/* IDirect3DRMTexture2::GetDecalSize of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetDecalSize(IDirect3DRMTexture2 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::GetDecalOrigin of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetDecalOrigin(IDirect3DRMTexture2 *This, LONG FAR * a0, LONG FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::GetImage of an interpolator: not a key. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetImage(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::GetShades of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetShades(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::GetColors of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetColors(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::GetDecalScale of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetDecalScale(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::GetDecalTransparency of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetDecalTransparency(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::GetDecalTransparentColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMTexture2_GetDecalTransparentColor(IDirect3DRMTexture2 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture2::InitFromImage of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_InitFromImage(IDirect3DRMTexture2 *This, LPD3DRMIMAGE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::InitFromResource2 of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_InitFromResource2(IDirect3DRMTexture2 *This, HMODULE a0, LPCSTR a1, LPCSTR a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture2::GenerateMIPMap of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture2_GenerateMIPMap(IDirect3DRMTexture2 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::QueryInterface of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_QueryInterface(IDirect3DRMTexture3 *This, REFIID a0, LPVOID FAR * a1) {
  return rm_obj_QueryInterface(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::AddRef of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture3_AddRef(IDirect3DRMTexture3 *This) {
  return rm_obj_AddRef(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMTexture3::Release of an interpolator (a key). */
static ULONG STDMETHODCALLTYPE k_IDirect3DRMTexture3_Release(IDirect3DRMTexture3 *This) {
  return rm_obj_Release(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMTexture3::Clone of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_Clone(IDirect3DRMTexture3 *This, LPUNKNOWN a0, REFIID a1, LPVOID FAR * a2) {
  return rm_obj_Clone(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1, a2);
}

/* IDirect3DRMTexture3::AddDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_AddDestroyCallback(IDirect3DRMTexture3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_AddDestroyCallback(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::DeleteDestroyCallback of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_DeleteDestroyCallback(IDirect3DRMTexture3 *This, D3DRMOBJECTCALLBACK a0, LPVOID a1) {
  return rm_obj_DeleteDestroyCallback(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::SetAppData of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetAppData(IDirect3DRMTexture3 *This, DWORD a0) {
  return rm_obj_SetAppData(&RM_SELF(This, rm_ik, ik3)->hdr, a0);
}

/* IDirect3DRMTexture3::GetAppData of an interpolator (a key). */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetAppData(IDirect3DRMTexture3 *This) {
  return rm_obj_GetAppData(&RM_SELF(This, rm_ik, ik3)->hdr);
}

/* IDirect3DRMTexture3::SetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetName(IDirect3DRMTexture3 *This, LPCSTR a0) {
  return rm_obj_SetName(&RM_SELF(This, rm_ik, ik3)->hdr, a0);
}

/* IDirect3DRMTexture3::GetName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetName(IDirect3DRMTexture3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetName(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::GetClassName of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetClassName(IDirect3DRMTexture3 *This, LPDWORD a0, LPSTR a1) {
  return rm_obj_GetClassName(&RM_SELF(This, rm_ik, ik3)->hdr, a0, a1);
}

/* IDirect3DRMTexture3::InitFromFile of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_InitFromFile(IDirect3DRMTexture3 *This, const char FAR * a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::InitFromSurface of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_InitFromSurface(IDirect3DRMTexture3 *This, LPDIRECTDRAWSURFACE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::InitFromResource of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_InitFromResource(IDirect3DRMTexture3 *This, HRSRC a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::Changed of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_Changed(IDirect3DRMTexture3 *This, DWORD a0, DWORD a1, LPRECT a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetColors of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetColors(IDirect3DRMTexture3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetShades of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetShades(IDirect3DRMTexture3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetDecalSize of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDecalSize(IDirect3DRMTexture3 *This, D3DVALUE a0, D3DVALUE a1) {
  return rm_ik_SetDecalSize(RM_SELF(This, rm_ik, ik3), a0, a1);
}

/* IDirect3DRMTexture3::SetDecalOrigin of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDecalOrigin(IDirect3DRMTexture3 *This, LONG a0, LONG a1) {
  return rm_ik_SetDecalOrigin(RM_SELF(This, rm_ik, ik3), a0, a1);
}

/* IDirect3DRMTexture3::SetDecalScale of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDecalScale(IDirect3DRMTexture3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetDecalTransparency of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDecalTransparency(IDirect3DRMTexture3 *This, BOOL a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetDecalTransparentColor of an interpolator (a key). */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDecalTransparentColor(IDirect3DRMTexture3 *This, D3DCOLOR a0) {
  return rm_ik_SetDecalTransparentColor(RM_SELF(This, rm_ik, ik3), a0);
}

/* IDirect3DRMTexture3::GetDecalSize of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetDecalSize(IDirect3DRMTexture3 *This, D3DVALUE FAR * a0, D3DVALUE FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::GetDecalOrigin of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetDecalOrigin(IDirect3DRMTexture3 *This, LONG FAR * a0, LONG FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::GetImage of an interpolator: not a key. */
static D3DRMIMAGE FAR * STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetImage(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::GetShades of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetShades(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::GetColors of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetColors(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::GetDecalScale of an interpolator: not a key. */
static DWORD STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetDecalScale(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::GetDecalTransparency of an interpolator: not a key. */
static BOOL STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetDecalTransparency(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::GetDecalTransparentColor of an interpolator: not a key. */
static D3DCOLOR STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetDecalTransparentColor(IDirect3DRMTexture3 *This) {
  (void)This;
  return 0;
}

/* IDirect3DRMTexture3::InitFromImage of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_InitFromImage(IDirect3DRMTexture3 *This, LPD3DRMIMAGE a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::InitFromResource2 of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_InitFromResource2(IDirect3DRMTexture3 *This, HMODULE a0, LPCSTR a1, LPCSTR a2) {
  (void)This;
  (void)a0;
  (void)a1;
  (void)a2;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::GenerateMIPMap of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GenerateMIPMap(IDirect3DRMTexture3 *This, DWORD a0) {
  (void)This;
  (void)a0;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::GetSurface of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetSurface(IDirect3DRMTexture3 *This, DWORD a0, LPDIRECTDRAWSURFACE FAR * a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetCacheOptions of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetCacheOptions(IDirect3DRMTexture3 *This, LONG a0, DWORD a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::GetCacheOptions of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_GetCacheOptions(IDirect3DRMTexture3 *This, LPLONG a0, LPDWORD a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetDownsampleCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetDownsampleCallback(IDirect3DRMTexture3 *This, D3DRMDOWNSAMPLECALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMTexture3::SetValidationCallback of an interpolator: not a key. */
static HRESULT STDMETHODCALLTYPE k_IDirect3DRMTexture3_SetValidationCallback(IDirect3DRMTexture3 *This, D3DRMVALIDATIONCALLBACK a0, LPVOID a1) {
  (void)This;
  (void)a0;
  (void)a1;
  return D3DRMERR_BADOBJECT;
}

/* The vtable of IDirect3DRM. */
static const IDirect3DRMVtbl IDirect3DRM_vtbl = {
    t_IDirect3DRM_QueryInterface,
    t_IDirect3DRM_AddRef,
    t_IDirect3DRM_Release,
    t_IDirect3DRM_CreateObject,
    t_IDirect3DRM_CreateFrame,
    t_IDirect3DRM_CreateMesh,
    t_IDirect3DRM_CreateMeshBuilder,
    t_IDirect3DRM_CreateFace,
    t_IDirect3DRM_CreateAnimation,
    t_IDirect3DRM_CreateAnimationSet,
    t_IDirect3DRM_CreateTexture,
    t_IDirect3DRM_CreateLight,
    t_IDirect3DRM_CreateLightRGB,
    t_IDirect3DRM_CreateMaterial,
    t_IDirect3DRM_CreateDevice,
    t_IDirect3DRM_CreateDeviceFromSurface,
    t_IDirect3DRM_CreateDeviceFromD3D,
    t_IDirect3DRM_CreateDeviceFromClipper,
    t_IDirect3DRM_CreateTextureFromSurface,
    t_IDirect3DRM_CreateShadow,
    t_IDirect3DRM_CreateViewport,
    t_IDirect3DRM_CreateWrap,
    t_IDirect3DRM_CreateUserVisual,
    t_IDirect3DRM_LoadTexture,
    t_IDirect3DRM_LoadTextureFromResource,
    t_IDirect3DRM_SetSearchPath,
    t_IDirect3DRM_AddSearchPath,
    t_IDirect3DRM_GetSearchPath,
    t_IDirect3DRM_SetDefaultTextureColors,
    t_IDirect3DRM_SetDefaultTextureShades,
    t_IDirect3DRM_GetDevices,
    t_IDirect3DRM_GetNamedObject,
    t_IDirect3DRM_EnumerateObjects,
    t_IDirect3DRM_Load,
    t_IDirect3DRM_Tick,
};

/* The vtable of IDirect3DRM2. */
static const IDirect3DRM2Vtbl IDirect3DRM2_vtbl = {
    t_IDirect3DRM2_QueryInterface,
    t_IDirect3DRM2_AddRef,
    t_IDirect3DRM2_Release,
    t_IDirect3DRM2_CreateObject,
    t_IDirect3DRM2_CreateFrame,
    t_IDirect3DRM2_CreateMesh,
    t_IDirect3DRM2_CreateMeshBuilder,
    t_IDirect3DRM2_CreateFace,
    t_IDirect3DRM2_CreateAnimation,
    t_IDirect3DRM2_CreateAnimationSet,
    t_IDirect3DRM2_CreateTexture,
    t_IDirect3DRM2_CreateLight,
    t_IDirect3DRM2_CreateLightRGB,
    t_IDirect3DRM2_CreateMaterial,
    t_IDirect3DRM2_CreateDevice,
    t_IDirect3DRM2_CreateDeviceFromSurface,
    t_IDirect3DRM2_CreateDeviceFromD3D,
    t_IDirect3DRM2_CreateDeviceFromClipper,
    t_IDirect3DRM2_CreateTextureFromSurface,
    t_IDirect3DRM2_CreateShadow,
    t_IDirect3DRM2_CreateViewport,
    t_IDirect3DRM2_CreateWrap,
    t_IDirect3DRM2_CreateUserVisual,
    t_IDirect3DRM2_LoadTexture,
    t_IDirect3DRM2_LoadTextureFromResource,
    t_IDirect3DRM2_SetSearchPath,
    t_IDirect3DRM2_AddSearchPath,
    t_IDirect3DRM2_GetSearchPath,
    t_IDirect3DRM2_SetDefaultTextureColors,
    t_IDirect3DRM2_SetDefaultTextureShades,
    t_IDirect3DRM2_GetDevices,
    t_IDirect3DRM2_GetNamedObject,
    t_IDirect3DRM2_EnumerateObjects,
    t_IDirect3DRM2_Load,
    t_IDirect3DRM2_Tick,
    t_IDirect3DRM2_CreateProgressiveMesh,
};

/* The vtable of IDirect3DRM3. */
static const IDirect3DRM3Vtbl IDirect3DRM3_vtbl = {
    t_IDirect3DRM3_QueryInterface,
    t_IDirect3DRM3_AddRef,
    t_IDirect3DRM3_Release,
    t_IDirect3DRM3_CreateObject,
    t_IDirect3DRM3_CreateFrame,
    t_IDirect3DRM3_CreateMesh,
    t_IDirect3DRM3_CreateMeshBuilder,
    t_IDirect3DRM3_CreateFace,
    t_IDirect3DRM3_CreateAnimation,
    t_IDirect3DRM3_CreateAnimationSet,
    t_IDirect3DRM3_CreateTexture,
    t_IDirect3DRM3_CreateLight,
    t_IDirect3DRM3_CreateLightRGB,
    t_IDirect3DRM3_CreateMaterial,
    t_IDirect3DRM3_CreateDevice,
    t_IDirect3DRM3_CreateDeviceFromSurface,
    t_IDirect3DRM3_CreateDeviceFromD3D,
    t_IDirect3DRM3_CreateDeviceFromClipper,
    t_IDirect3DRM3_CreateTextureFromSurface,
    t_IDirect3DRM3_CreateShadow,
    t_IDirect3DRM3_CreateViewport,
    t_IDirect3DRM3_CreateWrap,
    t_IDirect3DRM3_CreateUserVisual,
    t_IDirect3DRM3_LoadTexture,
    t_IDirect3DRM3_LoadTextureFromResource,
    t_IDirect3DRM3_SetSearchPath,
    t_IDirect3DRM3_AddSearchPath,
    t_IDirect3DRM3_GetSearchPath,
    t_IDirect3DRM3_SetDefaultTextureColors,
    t_IDirect3DRM3_SetDefaultTextureShades,
    t_IDirect3DRM3_GetDevices,
    t_IDirect3DRM3_GetNamedObject,
    t_IDirect3DRM3_EnumerateObjects,
    t_IDirect3DRM3_Load,
    t_IDirect3DRM3_Tick,
    t_IDirect3DRM3_CreateProgressiveMesh,
    t_IDirect3DRM3_RegisterClient,
    t_IDirect3DRM3_UnregisterClient,
    t_IDirect3DRM3_CreateClippedVisual,
    t_IDirect3DRM3_SetOptions,
    t_IDirect3DRM3_GetOptions,
};

/* The vtable of IDirect3DRMDevice. */
static const IDirect3DRMDeviceVtbl IDirect3DRMDevice_vtbl = {
    t_IDirect3DRMDevice_QueryInterface,
    t_IDirect3DRMDevice_AddRef,
    t_IDirect3DRMDevice_Release,
    t_IDirect3DRMDevice_Clone,
    t_IDirect3DRMDevice_AddDestroyCallback,
    t_IDirect3DRMDevice_DeleteDestroyCallback,
    t_IDirect3DRMDevice_SetAppData,
    t_IDirect3DRMDevice_GetAppData,
    t_IDirect3DRMDevice_SetName,
    t_IDirect3DRMDevice_GetName,
    t_IDirect3DRMDevice_GetClassName,
    t_IDirect3DRMDevice_Init,
    t_IDirect3DRMDevice_InitFromD3D,
    t_IDirect3DRMDevice_InitFromClipper,
    t_IDirect3DRMDevice_Update,
    t_IDirect3DRMDevice_AddUpdateCallback,
    t_IDirect3DRMDevice_DeleteUpdateCallback,
    t_IDirect3DRMDevice_SetBufferCount,
    t_IDirect3DRMDevice_GetBufferCount,
    t_IDirect3DRMDevice_SetDither,
    t_IDirect3DRMDevice_SetShades,
    t_IDirect3DRMDevice_SetQuality,
    t_IDirect3DRMDevice_SetTextureQuality,
    t_IDirect3DRMDevice_GetViewports,
    t_IDirect3DRMDevice_GetDither,
    t_IDirect3DRMDevice_GetShades,
    t_IDirect3DRMDevice_GetHeight,
    t_IDirect3DRMDevice_GetWidth,
    t_IDirect3DRMDevice_GetTrianglesDrawn,
    t_IDirect3DRMDevice_GetWireframeOptions,
    t_IDirect3DRMDevice_GetQuality,
    t_IDirect3DRMDevice_GetColorModel,
    t_IDirect3DRMDevice_GetTextureQuality,
    t_IDirect3DRMDevice_GetDirect3DDevice,
};

/* The vtable of IDirect3DRMDevice2. */
static const IDirect3DRMDevice2Vtbl IDirect3DRMDevice2_vtbl = {
    t_IDirect3DRMDevice2_QueryInterface,
    t_IDirect3DRMDevice2_AddRef,
    t_IDirect3DRMDevice2_Release,
    t_IDirect3DRMDevice2_Clone,
    t_IDirect3DRMDevice2_AddDestroyCallback,
    t_IDirect3DRMDevice2_DeleteDestroyCallback,
    t_IDirect3DRMDevice2_SetAppData,
    t_IDirect3DRMDevice2_GetAppData,
    t_IDirect3DRMDevice2_SetName,
    t_IDirect3DRMDevice2_GetName,
    t_IDirect3DRMDevice2_GetClassName,
    t_IDirect3DRMDevice2_Init,
    t_IDirect3DRMDevice2_InitFromD3D,
    t_IDirect3DRMDevice2_InitFromClipper,
    t_IDirect3DRMDevice2_Update,
    t_IDirect3DRMDevice2_AddUpdateCallback,
    t_IDirect3DRMDevice2_DeleteUpdateCallback,
    t_IDirect3DRMDevice2_SetBufferCount,
    t_IDirect3DRMDevice2_GetBufferCount,
    t_IDirect3DRMDevice2_SetDither,
    t_IDirect3DRMDevice2_SetShades,
    t_IDirect3DRMDevice2_SetQuality,
    t_IDirect3DRMDevice2_SetTextureQuality,
    t_IDirect3DRMDevice2_GetViewports,
    t_IDirect3DRMDevice2_GetDither,
    t_IDirect3DRMDevice2_GetShades,
    t_IDirect3DRMDevice2_GetHeight,
    t_IDirect3DRMDevice2_GetWidth,
    t_IDirect3DRMDevice2_GetTrianglesDrawn,
    t_IDirect3DRMDevice2_GetWireframeOptions,
    t_IDirect3DRMDevice2_GetQuality,
    t_IDirect3DRMDevice2_GetColorModel,
    t_IDirect3DRMDevice2_GetTextureQuality,
    t_IDirect3DRMDevice2_GetDirect3DDevice,
    t_IDirect3DRMDevice2_InitFromD3D2,
    t_IDirect3DRMDevice2_InitFromSurface,
    t_IDirect3DRMDevice2_SetRenderMode,
    t_IDirect3DRMDevice2_GetRenderMode,
    t_IDirect3DRMDevice2_GetDirect3DDevice2,
};

/* The vtable of IDirect3DRMDevice3. */
static const IDirect3DRMDevice3Vtbl IDirect3DRMDevice3_vtbl = {
    t_IDirect3DRMDevice3_QueryInterface,
    t_IDirect3DRMDevice3_AddRef,
    t_IDirect3DRMDevice3_Release,
    t_IDirect3DRMDevice3_Clone,
    t_IDirect3DRMDevice3_AddDestroyCallback,
    t_IDirect3DRMDevice3_DeleteDestroyCallback,
    t_IDirect3DRMDevice3_SetAppData,
    t_IDirect3DRMDevice3_GetAppData,
    t_IDirect3DRMDevice3_SetName,
    t_IDirect3DRMDevice3_GetName,
    t_IDirect3DRMDevice3_GetClassName,
    t_IDirect3DRMDevice3_Init,
    t_IDirect3DRMDevice3_InitFromD3D,
    t_IDirect3DRMDevice3_InitFromClipper,
    t_IDirect3DRMDevice3_Update,
    t_IDirect3DRMDevice3_AddUpdateCallback,
    t_IDirect3DRMDevice3_DeleteUpdateCallback,
    t_IDirect3DRMDevice3_SetBufferCount,
    t_IDirect3DRMDevice3_GetBufferCount,
    t_IDirect3DRMDevice3_SetDither,
    t_IDirect3DRMDevice3_SetShades,
    t_IDirect3DRMDevice3_SetQuality,
    t_IDirect3DRMDevice3_SetTextureQuality,
    t_IDirect3DRMDevice3_GetViewports,
    t_IDirect3DRMDevice3_GetDither,
    t_IDirect3DRMDevice3_GetShades,
    t_IDirect3DRMDevice3_GetHeight,
    t_IDirect3DRMDevice3_GetWidth,
    t_IDirect3DRMDevice3_GetTrianglesDrawn,
    t_IDirect3DRMDevice3_GetWireframeOptions,
    t_IDirect3DRMDevice3_GetQuality,
    t_IDirect3DRMDevice3_GetColorModel,
    t_IDirect3DRMDevice3_GetTextureQuality,
    t_IDirect3DRMDevice3_GetDirect3DDevice,
    t_IDirect3DRMDevice3_InitFromD3D2,
    t_IDirect3DRMDevice3_InitFromSurface,
    t_IDirect3DRMDevice3_SetRenderMode,
    t_IDirect3DRMDevice3_GetRenderMode,
    t_IDirect3DRMDevice3_GetDirect3DDevice2,
    t_IDirect3DRMDevice3_FindPreferredTextureFormat,
    t_IDirect3DRMDevice3_RenderStateChange,
    t_IDirect3DRMDevice3_LightStateChange,
    t_IDirect3DRMDevice3_GetStateChangeOptions,
    t_IDirect3DRMDevice3_SetStateChangeOptions,
};

/* The vtable of IDirect3DRMWinDevice. */
static const IDirect3DRMWinDeviceVtbl IDirect3DRMWinDevice_vtbl = {
    t_IDirect3DRMWinDevice_QueryInterface,
    t_IDirect3DRMWinDevice_AddRef,
    t_IDirect3DRMWinDevice_Release,
    t_IDirect3DRMWinDevice_Clone,
    t_IDirect3DRMWinDevice_AddDestroyCallback,
    t_IDirect3DRMWinDevice_DeleteDestroyCallback,
    t_IDirect3DRMWinDevice_SetAppData,
    t_IDirect3DRMWinDevice_GetAppData,
    t_IDirect3DRMWinDevice_SetName,
    t_IDirect3DRMWinDevice_GetName,
    t_IDirect3DRMWinDevice_GetClassName,
    t_IDirect3DRMWinDevice_HandlePaint,
    t_IDirect3DRMWinDevice_HandleActivate,
};

/* The vtable of IDirect3DRMViewport. */
static const IDirect3DRMViewportVtbl IDirect3DRMViewport_vtbl = {
    t_IDirect3DRMViewport_QueryInterface,
    t_IDirect3DRMViewport_AddRef,
    t_IDirect3DRMViewport_Release,
    t_IDirect3DRMViewport_Clone,
    t_IDirect3DRMViewport_AddDestroyCallback,
    t_IDirect3DRMViewport_DeleteDestroyCallback,
    t_IDirect3DRMViewport_SetAppData,
    t_IDirect3DRMViewport_GetAppData,
    t_IDirect3DRMViewport_SetName,
    t_IDirect3DRMViewport_GetName,
    t_IDirect3DRMViewport_GetClassName,
    t_IDirect3DRMViewport_Init,
    t_IDirect3DRMViewport_Clear,
    t_IDirect3DRMViewport_Render,
    t_IDirect3DRMViewport_SetFront,
    t_IDirect3DRMViewport_SetBack,
    t_IDirect3DRMViewport_SetField,
    t_IDirect3DRMViewport_SetUniformScaling,
    t_IDirect3DRMViewport_SetCamera,
    t_IDirect3DRMViewport_SetProjection,
    t_IDirect3DRMViewport_Transform,
    t_IDirect3DRMViewport_InverseTransform,
    t_IDirect3DRMViewport_Configure,
    t_IDirect3DRMViewport_ForceUpdate,
    t_IDirect3DRMViewport_SetPlane,
    t_IDirect3DRMViewport_GetCamera,
    t_IDirect3DRMViewport_GetDevice,
    t_IDirect3DRMViewport_GetPlane,
    t_IDirect3DRMViewport_Pick,
    t_IDirect3DRMViewport_GetUniformScaling,
    t_IDirect3DRMViewport_GetX,
    t_IDirect3DRMViewport_GetY,
    t_IDirect3DRMViewport_GetWidth,
    t_IDirect3DRMViewport_GetHeight,
    t_IDirect3DRMViewport_GetField,
    t_IDirect3DRMViewport_GetBack,
    t_IDirect3DRMViewport_GetFront,
    t_IDirect3DRMViewport_GetProjection,
    t_IDirect3DRMViewport_GetDirect3DViewport,
};

/* The vtable of IDirect3DRMViewport2. */
static const IDirect3DRMViewport2Vtbl IDirect3DRMViewport2_vtbl = {
    t_IDirect3DRMViewport2_QueryInterface,
    t_IDirect3DRMViewport2_AddRef,
    t_IDirect3DRMViewport2_Release,
    t_IDirect3DRMViewport2_Clone,
    t_IDirect3DRMViewport2_AddDestroyCallback,
    t_IDirect3DRMViewport2_DeleteDestroyCallback,
    t_IDirect3DRMViewport2_SetAppData,
    t_IDirect3DRMViewport2_GetAppData,
    t_IDirect3DRMViewport2_SetName,
    t_IDirect3DRMViewport2_GetName,
    t_IDirect3DRMViewport2_GetClassName,
    t_IDirect3DRMViewport2_Init,
    t_IDirect3DRMViewport2_Clear,
    t_IDirect3DRMViewport2_Render,
    t_IDirect3DRMViewport2_SetFront,
    t_IDirect3DRMViewport2_SetBack,
    t_IDirect3DRMViewport2_SetField,
    t_IDirect3DRMViewport2_SetUniformScaling,
    t_IDirect3DRMViewport2_SetCamera,
    t_IDirect3DRMViewport2_SetProjection,
    t_IDirect3DRMViewport2_Transform,
    t_IDirect3DRMViewport2_InverseTransform,
    t_IDirect3DRMViewport2_Configure,
    t_IDirect3DRMViewport2_ForceUpdate,
    t_IDirect3DRMViewport2_SetPlane,
    t_IDirect3DRMViewport2_GetCamera,
    t_IDirect3DRMViewport2_GetDevice,
    t_IDirect3DRMViewport2_GetPlane,
    t_IDirect3DRMViewport2_Pick,
    t_IDirect3DRMViewport2_GetUniformScaling,
    t_IDirect3DRMViewport2_GetX,
    t_IDirect3DRMViewport2_GetY,
    t_IDirect3DRMViewport2_GetWidth,
    t_IDirect3DRMViewport2_GetHeight,
    t_IDirect3DRMViewport2_GetField,
    t_IDirect3DRMViewport2_GetBack,
    t_IDirect3DRMViewport2_GetFront,
    t_IDirect3DRMViewport2_GetProjection,
    t_IDirect3DRMViewport2_GetDirect3DViewport,
};

/* The vtable of IDirect3DRMFrame. */
static const IDirect3DRMFrameVtbl IDirect3DRMFrame_vtbl = {
    t_IDirect3DRMFrame_QueryInterface,
    t_IDirect3DRMFrame_AddRef,
    t_IDirect3DRMFrame_Release,
    t_IDirect3DRMFrame_Clone,
    t_IDirect3DRMFrame_AddDestroyCallback,
    t_IDirect3DRMFrame_DeleteDestroyCallback,
    t_IDirect3DRMFrame_SetAppData,
    t_IDirect3DRMFrame_GetAppData,
    t_IDirect3DRMFrame_SetName,
    t_IDirect3DRMFrame_GetName,
    t_IDirect3DRMFrame_GetClassName,
    t_IDirect3DRMFrame_AddChild,
    t_IDirect3DRMFrame_AddLight,
    t_IDirect3DRMFrame_AddMoveCallback,
    t_IDirect3DRMFrame_AddTransform,
    t_IDirect3DRMFrame_AddTranslation,
    t_IDirect3DRMFrame_AddScale,
    t_IDirect3DRMFrame_AddRotation,
    t_IDirect3DRMFrame_AddVisual,
    t_IDirect3DRMFrame_GetChildren,
    t_IDirect3DRMFrame_GetColor,
    t_IDirect3DRMFrame_GetLights,
    t_IDirect3DRMFrame_GetMaterialMode,
    t_IDirect3DRMFrame_GetParent,
    t_IDirect3DRMFrame_GetPosition,
    t_IDirect3DRMFrame_GetRotation,
    t_IDirect3DRMFrame_GetScene,
    t_IDirect3DRMFrame_GetSortMode,
    t_IDirect3DRMFrame_GetTexture,
    t_IDirect3DRMFrame_GetTransform,
    t_IDirect3DRMFrame_GetVelocity,
    t_IDirect3DRMFrame_GetOrientation,
    t_IDirect3DRMFrame_GetVisuals,
    t_IDirect3DRMFrame_GetTextureTopology,
    t_IDirect3DRMFrame_InverseTransform,
    t_IDirect3DRMFrame_Load,
    t_IDirect3DRMFrame_LookAt,
    t_IDirect3DRMFrame_Move,
    t_IDirect3DRMFrame_DeleteChild,
    t_IDirect3DRMFrame_DeleteLight,
    t_IDirect3DRMFrame_DeleteMoveCallback,
    t_IDirect3DRMFrame_DeleteVisual,
    t_IDirect3DRMFrame_GetSceneBackground,
    t_IDirect3DRMFrame_GetSceneBackgroundDepth,
    t_IDirect3DRMFrame_GetSceneFogColor,
    t_IDirect3DRMFrame_GetSceneFogEnable,
    t_IDirect3DRMFrame_GetSceneFogMode,
    t_IDirect3DRMFrame_GetSceneFogParams,
    t_IDirect3DRMFrame_SetSceneBackground,
    t_IDirect3DRMFrame_SetSceneBackgroundRGB,
    t_IDirect3DRMFrame_SetSceneBackgroundDepth,
    t_IDirect3DRMFrame_SetSceneBackgroundImage,
    t_IDirect3DRMFrame_SetSceneFogEnable,
    t_IDirect3DRMFrame_SetSceneFogColor,
    t_IDirect3DRMFrame_SetSceneFogMode,
    t_IDirect3DRMFrame_SetSceneFogParams,
    t_IDirect3DRMFrame_SetColor,
    t_IDirect3DRMFrame_SetColorRGB,
    t_IDirect3DRMFrame_GetZbufferMode,
    t_IDirect3DRMFrame_SetMaterialMode,
    t_IDirect3DRMFrame_SetOrientation,
    t_IDirect3DRMFrame_SetPosition,
    t_IDirect3DRMFrame_SetRotation,
    t_IDirect3DRMFrame_SetSortMode,
    t_IDirect3DRMFrame_SetTexture,
    t_IDirect3DRMFrame_SetTextureTopology,
    t_IDirect3DRMFrame_SetVelocity,
    t_IDirect3DRMFrame_SetZbufferMode,
    t_IDirect3DRMFrame_Transform,
};

/* The vtable of IDirect3DRMFrame2. */
static const IDirect3DRMFrame2Vtbl IDirect3DRMFrame2_vtbl = {
    t_IDirect3DRMFrame2_QueryInterface,
    t_IDirect3DRMFrame2_AddRef,
    t_IDirect3DRMFrame2_Release,
    t_IDirect3DRMFrame2_Clone,
    t_IDirect3DRMFrame2_AddDestroyCallback,
    t_IDirect3DRMFrame2_DeleteDestroyCallback,
    t_IDirect3DRMFrame2_SetAppData,
    t_IDirect3DRMFrame2_GetAppData,
    t_IDirect3DRMFrame2_SetName,
    t_IDirect3DRMFrame2_GetName,
    t_IDirect3DRMFrame2_GetClassName,
    t_IDirect3DRMFrame2_AddChild,
    t_IDirect3DRMFrame2_AddLight,
    t_IDirect3DRMFrame2_AddMoveCallback,
    t_IDirect3DRMFrame2_AddTransform,
    t_IDirect3DRMFrame2_AddTranslation,
    t_IDirect3DRMFrame2_AddScale,
    t_IDirect3DRMFrame2_AddRotation,
    t_IDirect3DRMFrame2_AddVisual,
    t_IDirect3DRMFrame2_GetChildren,
    t_IDirect3DRMFrame2_GetColor,
    t_IDirect3DRMFrame2_GetLights,
    t_IDirect3DRMFrame2_GetMaterialMode,
    t_IDirect3DRMFrame2_GetParent,
    t_IDirect3DRMFrame2_GetPosition,
    t_IDirect3DRMFrame2_GetRotation,
    t_IDirect3DRMFrame2_GetScene,
    t_IDirect3DRMFrame2_GetSortMode,
    t_IDirect3DRMFrame2_GetTexture,
    t_IDirect3DRMFrame2_GetTransform,
    t_IDirect3DRMFrame2_GetVelocity,
    t_IDirect3DRMFrame2_GetOrientation,
    t_IDirect3DRMFrame2_GetVisuals,
    t_IDirect3DRMFrame2_GetTextureTopology,
    t_IDirect3DRMFrame2_InverseTransform,
    t_IDirect3DRMFrame2_Load,
    t_IDirect3DRMFrame2_LookAt,
    t_IDirect3DRMFrame2_Move,
    t_IDirect3DRMFrame2_DeleteChild,
    t_IDirect3DRMFrame2_DeleteLight,
    t_IDirect3DRMFrame2_DeleteMoveCallback,
    t_IDirect3DRMFrame2_DeleteVisual,
    t_IDirect3DRMFrame2_GetSceneBackground,
    t_IDirect3DRMFrame2_GetSceneBackgroundDepth,
    t_IDirect3DRMFrame2_GetSceneFogColor,
    t_IDirect3DRMFrame2_GetSceneFogEnable,
    t_IDirect3DRMFrame2_GetSceneFogMode,
    t_IDirect3DRMFrame2_GetSceneFogParams,
    t_IDirect3DRMFrame2_SetSceneBackground,
    t_IDirect3DRMFrame2_SetSceneBackgroundRGB,
    t_IDirect3DRMFrame2_SetSceneBackgroundDepth,
    t_IDirect3DRMFrame2_SetSceneBackgroundImage,
    t_IDirect3DRMFrame2_SetSceneFogEnable,
    t_IDirect3DRMFrame2_SetSceneFogColor,
    t_IDirect3DRMFrame2_SetSceneFogMode,
    t_IDirect3DRMFrame2_SetSceneFogParams,
    t_IDirect3DRMFrame2_SetColor,
    t_IDirect3DRMFrame2_SetColorRGB,
    t_IDirect3DRMFrame2_GetZbufferMode,
    t_IDirect3DRMFrame2_SetMaterialMode,
    t_IDirect3DRMFrame2_SetOrientation,
    t_IDirect3DRMFrame2_SetPosition,
    t_IDirect3DRMFrame2_SetRotation,
    t_IDirect3DRMFrame2_SetSortMode,
    t_IDirect3DRMFrame2_SetTexture,
    t_IDirect3DRMFrame2_SetTextureTopology,
    t_IDirect3DRMFrame2_SetVelocity,
    t_IDirect3DRMFrame2_SetZbufferMode,
    t_IDirect3DRMFrame2_Transform,
    t_IDirect3DRMFrame2_AddMoveCallback2,
    t_IDirect3DRMFrame2_GetBox,
    t_IDirect3DRMFrame2_GetBoxEnable,
    t_IDirect3DRMFrame2_GetAxes,
    t_IDirect3DRMFrame2_GetMaterial,
    t_IDirect3DRMFrame2_GetInheritAxes,
    t_IDirect3DRMFrame2_GetHierarchyBox,
    t_IDirect3DRMFrame2_SetBox,
    t_IDirect3DRMFrame2_SetBoxEnable,
    t_IDirect3DRMFrame2_SetAxes,
    t_IDirect3DRMFrame2_SetInheritAxes,
    t_IDirect3DRMFrame2_SetMaterial,
    t_IDirect3DRMFrame2_SetQuaternion,
    t_IDirect3DRMFrame2_RayPick,
    t_IDirect3DRMFrame2_Save,
};

/* The vtable of IDirect3DRMFrame3. */
static const IDirect3DRMFrame3Vtbl IDirect3DRMFrame3_vtbl = {
    t_IDirect3DRMFrame3_QueryInterface,
    t_IDirect3DRMFrame3_AddRef,
    t_IDirect3DRMFrame3_Release,
    t_IDirect3DRMFrame3_Clone,
    t_IDirect3DRMFrame3_AddDestroyCallback,
    t_IDirect3DRMFrame3_DeleteDestroyCallback,
    t_IDirect3DRMFrame3_SetAppData,
    t_IDirect3DRMFrame3_GetAppData,
    t_IDirect3DRMFrame3_SetName,
    t_IDirect3DRMFrame3_GetName,
    t_IDirect3DRMFrame3_GetClassName,
    t_IDirect3DRMFrame3_AddChild,
    t_IDirect3DRMFrame3_AddLight,
    t_IDirect3DRMFrame3_AddMoveCallback,
    t_IDirect3DRMFrame3_AddTransform,
    t_IDirect3DRMFrame3_AddTranslation,
    t_IDirect3DRMFrame3_AddScale,
    t_IDirect3DRMFrame3_AddRotation,
    t_IDirect3DRMFrame3_AddVisual,
    t_IDirect3DRMFrame3_GetChildren,
    t_IDirect3DRMFrame3_GetColor,
    t_IDirect3DRMFrame3_GetLights,
    t_IDirect3DRMFrame3_GetMaterialMode,
    t_IDirect3DRMFrame3_GetParent,
    t_IDirect3DRMFrame3_GetPosition,
    t_IDirect3DRMFrame3_GetRotation,
    t_IDirect3DRMFrame3_GetScene,
    t_IDirect3DRMFrame3_GetSortMode,
    t_IDirect3DRMFrame3_GetTexture,
    t_IDirect3DRMFrame3_GetTransform,
    t_IDirect3DRMFrame3_GetVelocity,
    t_IDirect3DRMFrame3_GetOrientation,
    t_IDirect3DRMFrame3_GetVisuals,
    t_IDirect3DRMFrame3_InverseTransform,
    t_IDirect3DRMFrame3_Load,
    t_IDirect3DRMFrame3_LookAt,
    t_IDirect3DRMFrame3_Move,
    t_IDirect3DRMFrame3_DeleteChild,
    t_IDirect3DRMFrame3_DeleteLight,
    t_IDirect3DRMFrame3_DeleteMoveCallback,
    t_IDirect3DRMFrame3_DeleteVisual,
    t_IDirect3DRMFrame3_GetSceneBackground,
    t_IDirect3DRMFrame3_GetSceneBackgroundDepth,
    t_IDirect3DRMFrame3_GetSceneFogColor,
    t_IDirect3DRMFrame3_GetSceneFogEnable,
    t_IDirect3DRMFrame3_GetSceneFogMode,
    t_IDirect3DRMFrame3_GetSceneFogParams,
    t_IDirect3DRMFrame3_SetSceneBackground,
    t_IDirect3DRMFrame3_SetSceneBackgroundRGB,
    t_IDirect3DRMFrame3_SetSceneBackgroundDepth,
    t_IDirect3DRMFrame3_SetSceneBackgroundImage,
    t_IDirect3DRMFrame3_SetSceneFogEnable,
    t_IDirect3DRMFrame3_SetSceneFogColor,
    t_IDirect3DRMFrame3_SetSceneFogMode,
    t_IDirect3DRMFrame3_SetSceneFogParams,
    t_IDirect3DRMFrame3_SetColor,
    t_IDirect3DRMFrame3_SetColorRGB,
    t_IDirect3DRMFrame3_GetZbufferMode,
    t_IDirect3DRMFrame3_SetMaterialMode,
    t_IDirect3DRMFrame3_SetOrientation,
    t_IDirect3DRMFrame3_SetPosition,
    t_IDirect3DRMFrame3_SetRotation,
    t_IDirect3DRMFrame3_SetSortMode,
    t_IDirect3DRMFrame3_SetTexture,
    t_IDirect3DRMFrame3_SetVelocity,
    t_IDirect3DRMFrame3_SetZbufferMode,
    t_IDirect3DRMFrame3_Transform,
    t_IDirect3DRMFrame3_GetBox,
    t_IDirect3DRMFrame3_GetBoxEnable,
    t_IDirect3DRMFrame3_GetAxes,
    t_IDirect3DRMFrame3_GetMaterial,
    t_IDirect3DRMFrame3_GetInheritAxes,
    t_IDirect3DRMFrame3_GetHierarchyBox,
    t_IDirect3DRMFrame3_SetBox,
    t_IDirect3DRMFrame3_SetBoxEnable,
    t_IDirect3DRMFrame3_SetAxes,
    t_IDirect3DRMFrame3_SetInheritAxes,
    t_IDirect3DRMFrame3_SetMaterial,
    t_IDirect3DRMFrame3_SetQuaternion,
    t_IDirect3DRMFrame3_RayPick,
    t_IDirect3DRMFrame3_Save,
    t_IDirect3DRMFrame3_TransformVectors,
    t_IDirect3DRMFrame3_InverseTransformVectors,
    t_IDirect3DRMFrame3_SetTraversalOptions,
    t_IDirect3DRMFrame3_GetTraversalOptions,
    t_IDirect3DRMFrame3_SetSceneFogMethod,
    t_IDirect3DRMFrame3_GetSceneFogMethod,
    t_IDirect3DRMFrame3_SetMaterialOverride,
    t_IDirect3DRMFrame3_GetMaterialOverride,
};

/* The vtable of IDirect3DRMMesh. */
static const IDirect3DRMMeshVtbl IDirect3DRMMesh_vtbl = {
    t_IDirect3DRMMesh_QueryInterface,
    t_IDirect3DRMMesh_AddRef,
    t_IDirect3DRMMesh_Release,
    t_IDirect3DRMMesh_Clone,
    t_IDirect3DRMMesh_AddDestroyCallback,
    t_IDirect3DRMMesh_DeleteDestroyCallback,
    t_IDirect3DRMMesh_SetAppData,
    t_IDirect3DRMMesh_GetAppData,
    t_IDirect3DRMMesh_SetName,
    t_IDirect3DRMMesh_GetName,
    t_IDirect3DRMMesh_GetClassName,
    t_IDirect3DRMMesh_Scale,
    t_IDirect3DRMMesh_Translate,
    t_IDirect3DRMMesh_GetBox,
    t_IDirect3DRMMesh_AddGroup,
    t_IDirect3DRMMesh_SetVertices,
    t_IDirect3DRMMesh_SetGroupColor,
    t_IDirect3DRMMesh_SetGroupColorRGB,
    t_IDirect3DRMMesh_SetGroupMapping,
    t_IDirect3DRMMesh_SetGroupQuality,
    t_IDirect3DRMMesh_SetGroupMaterial,
    t_IDirect3DRMMesh_SetGroupTexture,
    t_IDirect3DRMMesh_GetGroupCount,
    t_IDirect3DRMMesh_GetGroup,
    t_IDirect3DRMMesh_GetVertices,
    t_IDirect3DRMMesh_GetGroupColor,
    t_IDirect3DRMMesh_GetGroupMapping,
    t_IDirect3DRMMesh_GetGroupQuality,
    t_IDirect3DRMMesh_GetGroupMaterial,
    t_IDirect3DRMMesh_GetGroupTexture,
};

/* The vtable of IDirect3DRMMeshBuilder. */
static const IDirect3DRMMeshBuilderVtbl IDirect3DRMMeshBuilder_vtbl = {
    t_IDirect3DRMMeshBuilder_QueryInterface,
    t_IDirect3DRMMeshBuilder_AddRef,
    t_IDirect3DRMMeshBuilder_Release,
    t_IDirect3DRMMeshBuilder_Clone,
    t_IDirect3DRMMeshBuilder_AddDestroyCallback,
    t_IDirect3DRMMeshBuilder_DeleteDestroyCallback,
    t_IDirect3DRMMeshBuilder_SetAppData,
    t_IDirect3DRMMeshBuilder_GetAppData,
    t_IDirect3DRMMeshBuilder_SetName,
    t_IDirect3DRMMeshBuilder_GetName,
    t_IDirect3DRMMeshBuilder_GetClassName,
    t_IDirect3DRMMeshBuilder_Load,
    t_IDirect3DRMMeshBuilder_Save,
    t_IDirect3DRMMeshBuilder_Scale,
    t_IDirect3DRMMeshBuilder_Translate,
    t_IDirect3DRMMeshBuilder_SetColorSource,
    t_IDirect3DRMMeshBuilder_GetBox,
    t_IDirect3DRMMeshBuilder_GenerateNormals,
    t_IDirect3DRMMeshBuilder_GetColorSource,
    t_IDirect3DRMMeshBuilder_AddMesh,
    t_IDirect3DRMMeshBuilder_AddMeshBuilder,
    t_IDirect3DRMMeshBuilder_AddFrame,
    t_IDirect3DRMMeshBuilder_AddFace,
    t_IDirect3DRMMeshBuilder_AddFaces,
    t_IDirect3DRMMeshBuilder_ReserveSpace,
    t_IDirect3DRMMeshBuilder_SetColorRGB,
    t_IDirect3DRMMeshBuilder_SetColor,
    t_IDirect3DRMMeshBuilder_SetTexture,
    t_IDirect3DRMMeshBuilder_SetMaterial,
    t_IDirect3DRMMeshBuilder_SetTextureTopology,
    t_IDirect3DRMMeshBuilder_SetQuality,
    t_IDirect3DRMMeshBuilder_SetPerspective,
    t_IDirect3DRMMeshBuilder_SetVertex,
    t_IDirect3DRMMeshBuilder_SetNormal,
    t_IDirect3DRMMeshBuilder_SetTextureCoordinates,
    t_IDirect3DRMMeshBuilder_SetVertexColor,
    t_IDirect3DRMMeshBuilder_SetVertexColorRGB,
    t_IDirect3DRMMeshBuilder_GetFaces,
    t_IDirect3DRMMeshBuilder_GetVertices,
    t_IDirect3DRMMeshBuilder_GetTextureCoordinates,
    t_IDirect3DRMMeshBuilder_AddVertex,
    t_IDirect3DRMMeshBuilder_AddNormal,
    t_IDirect3DRMMeshBuilder_CreateFace,
    t_IDirect3DRMMeshBuilder_GetQuality,
    t_IDirect3DRMMeshBuilder_GetPerspective,
    t_IDirect3DRMMeshBuilder_GetFaceCount,
    t_IDirect3DRMMeshBuilder_GetVertexCount,
    t_IDirect3DRMMeshBuilder_GetVertexColor,
    t_IDirect3DRMMeshBuilder_CreateMesh,
};

/* The vtable of IDirect3DRMMeshBuilder2. */
static const IDirect3DRMMeshBuilder2Vtbl IDirect3DRMMeshBuilder2_vtbl = {
    t_IDirect3DRMMeshBuilder2_QueryInterface,
    t_IDirect3DRMMeshBuilder2_AddRef,
    t_IDirect3DRMMeshBuilder2_Release,
    t_IDirect3DRMMeshBuilder2_Clone,
    t_IDirect3DRMMeshBuilder2_AddDestroyCallback,
    t_IDirect3DRMMeshBuilder2_DeleteDestroyCallback,
    t_IDirect3DRMMeshBuilder2_SetAppData,
    t_IDirect3DRMMeshBuilder2_GetAppData,
    t_IDirect3DRMMeshBuilder2_SetName,
    t_IDirect3DRMMeshBuilder2_GetName,
    t_IDirect3DRMMeshBuilder2_GetClassName,
    t_IDirect3DRMMeshBuilder2_Load,
    t_IDirect3DRMMeshBuilder2_Save,
    t_IDirect3DRMMeshBuilder2_Scale,
    t_IDirect3DRMMeshBuilder2_Translate,
    t_IDirect3DRMMeshBuilder2_SetColorSource,
    t_IDirect3DRMMeshBuilder2_GetBox,
    t_IDirect3DRMMeshBuilder2_GenerateNormals,
    t_IDirect3DRMMeshBuilder2_GetColorSource,
    t_IDirect3DRMMeshBuilder2_AddMesh,
    t_IDirect3DRMMeshBuilder2_AddMeshBuilder,
    t_IDirect3DRMMeshBuilder2_AddFrame,
    t_IDirect3DRMMeshBuilder2_AddFace,
    t_IDirect3DRMMeshBuilder2_AddFaces,
    t_IDirect3DRMMeshBuilder2_ReserveSpace,
    t_IDirect3DRMMeshBuilder2_SetColorRGB,
    t_IDirect3DRMMeshBuilder2_SetColor,
    t_IDirect3DRMMeshBuilder2_SetTexture,
    t_IDirect3DRMMeshBuilder2_SetMaterial,
    t_IDirect3DRMMeshBuilder2_SetTextureTopology,
    t_IDirect3DRMMeshBuilder2_SetQuality,
    t_IDirect3DRMMeshBuilder2_SetPerspective,
    t_IDirect3DRMMeshBuilder2_SetVertex,
    t_IDirect3DRMMeshBuilder2_SetNormal,
    t_IDirect3DRMMeshBuilder2_SetTextureCoordinates,
    t_IDirect3DRMMeshBuilder2_SetVertexColor,
    t_IDirect3DRMMeshBuilder2_SetVertexColorRGB,
    t_IDirect3DRMMeshBuilder2_GetFaces,
    t_IDirect3DRMMeshBuilder2_GetVertices,
    t_IDirect3DRMMeshBuilder2_GetTextureCoordinates,
    t_IDirect3DRMMeshBuilder2_AddVertex,
    t_IDirect3DRMMeshBuilder2_AddNormal,
    t_IDirect3DRMMeshBuilder2_CreateFace,
    t_IDirect3DRMMeshBuilder2_GetQuality,
    t_IDirect3DRMMeshBuilder2_GetPerspective,
    t_IDirect3DRMMeshBuilder2_GetFaceCount,
    t_IDirect3DRMMeshBuilder2_GetVertexCount,
    t_IDirect3DRMMeshBuilder2_GetVertexColor,
    t_IDirect3DRMMeshBuilder2_CreateMesh,
    t_IDirect3DRMMeshBuilder2_GenerateNormals2,
    t_IDirect3DRMMeshBuilder2_GetFace,
};

/* The vtable of IDirect3DRMMeshBuilder3. */
static const IDirect3DRMMeshBuilder3Vtbl IDirect3DRMMeshBuilder3_vtbl = {
    t_IDirect3DRMMeshBuilder3_QueryInterface,
    t_IDirect3DRMMeshBuilder3_AddRef,
    t_IDirect3DRMMeshBuilder3_Release,
    t_IDirect3DRMMeshBuilder3_Clone,
    t_IDirect3DRMMeshBuilder3_AddDestroyCallback,
    t_IDirect3DRMMeshBuilder3_DeleteDestroyCallback,
    t_IDirect3DRMMeshBuilder3_SetAppData,
    t_IDirect3DRMMeshBuilder3_GetAppData,
    t_IDirect3DRMMeshBuilder3_SetName,
    t_IDirect3DRMMeshBuilder3_GetName,
    t_IDirect3DRMMeshBuilder3_GetClassName,
    t_IDirect3DRMMeshBuilder3_Load,
    t_IDirect3DRMMeshBuilder3_Save,
    t_IDirect3DRMMeshBuilder3_Scale,
    t_IDirect3DRMMeshBuilder3_Translate,
    t_IDirect3DRMMeshBuilder3_SetColorSource,
    t_IDirect3DRMMeshBuilder3_GetBox,
    t_IDirect3DRMMeshBuilder3_GenerateNormals,
    t_IDirect3DRMMeshBuilder3_GetColorSource,
    t_IDirect3DRMMeshBuilder3_AddMesh,
    t_IDirect3DRMMeshBuilder3_AddMeshBuilder,
    t_IDirect3DRMMeshBuilder3_AddFrame,
    t_IDirect3DRMMeshBuilder3_AddFace,
    t_IDirect3DRMMeshBuilder3_AddFaces,
    t_IDirect3DRMMeshBuilder3_ReserveSpace,
    t_IDirect3DRMMeshBuilder3_SetColorRGB,
    t_IDirect3DRMMeshBuilder3_SetColor,
    t_IDirect3DRMMeshBuilder3_SetTexture,
    t_IDirect3DRMMeshBuilder3_SetMaterial,
    t_IDirect3DRMMeshBuilder3_SetTextureTopology,
    t_IDirect3DRMMeshBuilder3_SetQuality,
    t_IDirect3DRMMeshBuilder3_SetPerspective,
    t_IDirect3DRMMeshBuilder3_SetVertex,
    t_IDirect3DRMMeshBuilder3_SetNormal,
    t_IDirect3DRMMeshBuilder3_SetTextureCoordinates,
    t_IDirect3DRMMeshBuilder3_SetVertexColor,
    t_IDirect3DRMMeshBuilder3_SetVertexColorRGB,
    t_IDirect3DRMMeshBuilder3_GetFaces,
    t_IDirect3DRMMeshBuilder3_GetGeometry,
    t_IDirect3DRMMeshBuilder3_GetTextureCoordinates,
    t_IDirect3DRMMeshBuilder3_AddVertex,
    t_IDirect3DRMMeshBuilder3_AddNormal,
    t_IDirect3DRMMeshBuilder3_CreateFace,
    t_IDirect3DRMMeshBuilder3_GetQuality,
    t_IDirect3DRMMeshBuilder3_GetPerspective,
    t_IDirect3DRMMeshBuilder3_GetFaceCount,
    t_IDirect3DRMMeshBuilder3_GetVertexCount,
    t_IDirect3DRMMeshBuilder3_GetVertexColor,
    t_IDirect3DRMMeshBuilder3_CreateMesh,
    t_IDirect3DRMMeshBuilder3_GetFace,
    t_IDirect3DRMMeshBuilder3_GetVertex,
    t_IDirect3DRMMeshBuilder3_GetNormal,
    t_IDirect3DRMMeshBuilder3_DeleteVertices,
    t_IDirect3DRMMeshBuilder3_DeleteNormals,
    t_IDirect3DRMMeshBuilder3_DeleteFace,
    t_IDirect3DRMMeshBuilder3_Empty,
    t_IDirect3DRMMeshBuilder3_Optimize,
    t_IDirect3DRMMeshBuilder3_AddFacesIndexed,
    t_IDirect3DRMMeshBuilder3_CreateSubMesh,
    t_IDirect3DRMMeshBuilder3_GetParentMesh,
    t_IDirect3DRMMeshBuilder3_GetSubMeshes,
    t_IDirect3DRMMeshBuilder3_DeleteSubMesh,
    t_IDirect3DRMMeshBuilder3_Enable,
    t_IDirect3DRMMeshBuilder3_GetEnable,
    t_IDirect3DRMMeshBuilder3_AddTriangles,
    t_IDirect3DRMMeshBuilder3_SetVertices,
    t_IDirect3DRMMeshBuilder3_GetVertices,
    t_IDirect3DRMMeshBuilder3_SetNormals,
    t_IDirect3DRMMeshBuilder3_GetNormals,
    t_IDirect3DRMMeshBuilder3_GetNormalCount,
};

/* The vtable of IDirect3DRMFace. */
static const IDirect3DRMFaceVtbl IDirect3DRMFace_vtbl = {
    t_IDirect3DRMFace_QueryInterface,
    t_IDirect3DRMFace_AddRef,
    t_IDirect3DRMFace_Release,
    t_IDirect3DRMFace_Clone,
    t_IDirect3DRMFace_AddDestroyCallback,
    t_IDirect3DRMFace_DeleteDestroyCallback,
    t_IDirect3DRMFace_SetAppData,
    t_IDirect3DRMFace_GetAppData,
    t_IDirect3DRMFace_SetName,
    t_IDirect3DRMFace_GetName,
    t_IDirect3DRMFace_GetClassName,
    t_IDirect3DRMFace_AddVertex,
    t_IDirect3DRMFace_AddVertexAndNormalIndexed,
    t_IDirect3DRMFace_SetColorRGB,
    t_IDirect3DRMFace_SetColor,
    t_IDirect3DRMFace_SetTexture,
    t_IDirect3DRMFace_SetTextureCoordinates,
    t_IDirect3DRMFace_SetMaterial,
    t_IDirect3DRMFace_SetTextureTopology,
    t_IDirect3DRMFace_GetVertex,
    t_IDirect3DRMFace_GetVertices,
    t_IDirect3DRMFace_GetTextureCoordinates,
    t_IDirect3DRMFace_GetTextureTopology,
    t_IDirect3DRMFace_GetNormal,
    t_IDirect3DRMFace_GetTexture,
    t_IDirect3DRMFace_GetMaterial,
    t_IDirect3DRMFace_GetVertexCount,
    t_IDirect3DRMFace_GetVertexIndex,
    t_IDirect3DRMFace_GetTextureCoordinateIndex,
    t_IDirect3DRMFace_GetColor,
};

/* The vtable of IDirect3DRMFace2. */
static const IDirect3DRMFace2Vtbl IDirect3DRMFace2_vtbl = {
    t_IDirect3DRMFace2_QueryInterface,
    t_IDirect3DRMFace2_AddRef,
    t_IDirect3DRMFace2_Release,
    t_IDirect3DRMFace2_Clone,
    t_IDirect3DRMFace2_AddDestroyCallback,
    t_IDirect3DRMFace2_DeleteDestroyCallback,
    t_IDirect3DRMFace2_SetAppData,
    t_IDirect3DRMFace2_GetAppData,
    t_IDirect3DRMFace2_SetName,
    t_IDirect3DRMFace2_GetName,
    t_IDirect3DRMFace2_GetClassName,
    t_IDirect3DRMFace2_AddVertex,
    t_IDirect3DRMFace2_AddVertexAndNormalIndexed,
    t_IDirect3DRMFace2_SetColorRGB,
    t_IDirect3DRMFace2_SetColor,
    t_IDirect3DRMFace2_SetTexture,
    t_IDirect3DRMFace2_SetTextureCoordinates,
    t_IDirect3DRMFace2_SetMaterial,
    t_IDirect3DRMFace2_SetTextureTopology,
    t_IDirect3DRMFace2_GetVertex,
    t_IDirect3DRMFace2_GetVertices,
    t_IDirect3DRMFace2_GetTextureCoordinates,
    t_IDirect3DRMFace2_GetTextureTopology,
    t_IDirect3DRMFace2_GetNormal,
    t_IDirect3DRMFace2_GetTexture,
    t_IDirect3DRMFace2_GetMaterial,
    t_IDirect3DRMFace2_GetVertexCount,
    t_IDirect3DRMFace2_GetVertexIndex,
    t_IDirect3DRMFace2_GetTextureCoordinateIndex,
    t_IDirect3DRMFace2_GetColor,
};

/* The vtable of IDirect3DRMLight. */
static const IDirect3DRMLightVtbl IDirect3DRMLight_vtbl = {
    t_IDirect3DRMLight_QueryInterface,
    t_IDirect3DRMLight_AddRef,
    t_IDirect3DRMLight_Release,
    t_IDirect3DRMLight_Clone,
    t_IDirect3DRMLight_AddDestroyCallback,
    t_IDirect3DRMLight_DeleteDestroyCallback,
    t_IDirect3DRMLight_SetAppData,
    t_IDirect3DRMLight_GetAppData,
    t_IDirect3DRMLight_SetName,
    t_IDirect3DRMLight_GetName,
    t_IDirect3DRMLight_GetClassName,
    t_IDirect3DRMLight_SetType,
    t_IDirect3DRMLight_SetColor,
    t_IDirect3DRMLight_SetColorRGB,
    t_IDirect3DRMLight_SetRange,
    t_IDirect3DRMLight_SetUmbra,
    t_IDirect3DRMLight_SetPenumbra,
    t_IDirect3DRMLight_SetConstantAttenuation,
    t_IDirect3DRMLight_SetLinearAttenuation,
    t_IDirect3DRMLight_SetQuadraticAttenuation,
    t_IDirect3DRMLight_GetRange,
    t_IDirect3DRMLight_GetUmbra,
    t_IDirect3DRMLight_GetPenumbra,
    t_IDirect3DRMLight_GetConstantAttenuation,
    t_IDirect3DRMLight_GetLinearAttenuation,
    t_IDirect3DRMLight_GetQuadraticAttenuation,
    t_IDirect3DRMLight_GetColor,
    t_IDirect3DRMLight_GetType,
    t_IDirect3DRMLight_SetEnableFrame,
    t_IDirect3DRMLight_GetEnableFrame,
};

/* The vtable of IDirect3DRMTexture. */
static const IDirect3DRMTextureVtbl IDirect3DRMTexture_vtbl = {
    t_IDirect3DRMTexture_QueryInterface,
    t_IDirect3DRMTexture_AddRef,
    t_IDirect3DRMTexture_Release,
    t_IDirect3DRMTexture_Clone,
    t_IDirect3DRMTexture_AddDestroyCallback,
    t_IDirect3DRMTexture_DeleteDestroyCallback,
    t_IDirect3DRMTexture_SetAppData,
    t_IDirect3DRMTexture_GetAppData,
    t_IDirect3DRMTexture_SetName,
    t_IDirect3DRMTexture_GetName,
    t_IDirect3DRMTexture_GetClassName,
    t_IDirect3DRMTexture_InitFromFile,
    t_IDirect3DRMTexture_InitFromSurface,
    t_IDirect3DRMTexture_InitFromResource,
    t_IDirect3DRMTexture_Changed,
    t_IDirect3DRMTexture_SetColors,
    t_IDirect3DRMTexture_SetShades,
    t_IDirect3DRMTexture_SetDecalSize,
    t_IDirect3DRMTexture_SetDecalOrigin,
    t_IDirect3DRMTexture_SetDecalScale,
    t_IDirect3DRMTexture_SetDecalTransparency,
    t_IDirect3DRMTexture_SetDecalTransparentColor,
    t_IDirect3DRMTexture_GetDecalSize,
    t_IDirect3DRMTexture_GetDecalOrigin,
    t_IDirect3DRMTexture_GetImage,
    t_IDirect3DRMTexture_GetShades,
    t_IDirect3DRMTexture_GetColors,
    t_IDirect3DRMTexture_GetDecalScale,
    t_IDirect3DRMTexture_GetDecalTransparency,
    t_IDirect3DRMTexture_GetDecalTransparentColor,
};

/* The vtable of IDirect3DRMTexture2. */
static const IDirect3DRMTexture2Vtbl IDirect3DRMTexture2_vtbl = {
    t_IDirect3DRMTexture2_QueryInterface,
    t_IDirect3DRMTexture2_AddRef,
    t_IDirect3DRMTexture2_Release,
    t_IDirect3DRMTexture2_Clone,
    t_IDirect3DRMTexture2_AddDestroyCallback,
    t_IDirect3DRMTexture2_DeleteDestroyCallback,
    t_IDirect3DRMTexture2_SetAppData,
    t_IDirect3DRMTexture2_GetAppData,
    t_IDirect3DRMTexture2_SetName,
    t_IDirect3DRMTexture2_GetName,
    t_IDirect3DRMTexture2_GetClassName,
    t_IDirect3DRMTexture2_InitFromFile,
    t_IDirect3DRMTexture2_InitFromSurface,
    t_IDirect3DRMTexture2_InitFromResource,
    t_IDirect3DRMTexture2_Changed,
    t_IDirect3DRMTexture2_SetColors,
    t_IDirect3DRMTexture2_SetShades,
    t_IDirect3DRMTexture2_SetDecalSize,
    t_IDirect3DRMTexture2_SetDecalOrigin,
    t_IDirect3DRMTexture2_SetDecalScale,
    t_IDirect3DRMTexture2_SetDecalTransparency,
    t_IDirect3DRMTexture2_SetDecalTransparentColor,
    t_IDirect3DRMTexture2_GetDecalSize,
    t_IDirect3DRMTexture2_GetDecalOrigin,
    t_IDirect3DRMTexture2_GetImage,
    t_IDirect3DRMTexture2_GetShades,
    t_IDirect3DRMTexture2_GetColors,
    t_IDirect3DRMTexture2_GetDecalScale,
    t_IDirect3DRMTexture2_GetDecalTransparency,
    t_IDirect3DRMTexture2_GetDecalTransparentColor,
    t_IDirect3DRMTexture2_InitFromImage,
    t_IDirect3DRMTexture2_InitFromResource2,
    t_IDirect3DRMTexture2_GenerateMIPMap,
};

/* The vtable of IDirect3DRMTexture3. */
static const IDirect3DRMTexture3Vtbl IDirect3DRMTexture3_vtbl = {
    t_IDirect3DRMTexture3_QueryInterface,
    t_IDirect3DRMTexture3_AddRef,
    t_IDirect3DRMTexture3_Release,
    t_IDirect3DRMTexture3_Clone,
    t_IDirect3DRMTexture3_AddDestroyCallback,
    t_IDirect3DRMTexture3_DeleteDestroyCallback,
    t_IDirect3DRMTexture3_SetAppData,
    t_IDirect3DRMTexture3_GetAppData,
    t_IDirect3DRMTexture3_SetName,
    t_IDirect3DRMTexture3_GetName,
    t_IDirect3DRMTexture3_GetClassName,
    t_IDirect3DRMTexture3_InitFromFile,
    t_IDirect3DRMTexture3_InitFromSurface,
    t_IDirect3DRMTexture3_InitFromResource,
    t_IDirect3DRMTexture3_Changed,
    t_IDirect3DRMTexture3_SetColors,
    t_IDirect3DRMTexture3_SetShades,
    t_IDirect3DRMTexture3_SetDecalSize,
    t_IDirect3DRMTexture3_SetDecalOrigin,
    t_IDirect3DRMTexture3_SetDecalScale,
    t_IDirect3DRMTexture3_SetDecalTransparency,
    t_IDirect3DRMTexture3_SetDecalTransparentColor,
    t_IDirect3DRMTexture3_GetDecalSize,
    t_IDirect3DRMTexture3_GetDecalOrigin,
    t_IDirect3DRMTexture3_GetImage,
    t_IDirect3DRMTexture3_GetShades,
    t_IDirect3DRMTexture3_GetColors,
    t_IDirect3DRMTexture3_GetDecalScale,
    t_IDirect3DRMTexture3_GetDecalTransparency,
    t_IDirect3DRMTexture3_GetDecalTransparentColor,
    t_IDirect3DRMTexture3_InitFromImage,
    t_IDirect3DRMTexture3_InitFromResource2,
    t_IDirect3DRMTexture3_GenerateMIPMap,
    t_IDirect3DRMTexture3_GetSurface,
    t_IDirect3DRMTexture3_SetCacheOptions,
    t_IDirect3DRMTexture3_GetCacheOptions,
    t_IDirect3DRMTexture3_SetDownsampleCallback,
    t_IDirect3DRMTexture3_SetValidationCallback,
};

/* The vtable of IDirect3DRMWrap. */
static const IDirect3DRMWrapVtbl IDirect3DRMWrap_vtbl = {
    t_IDirect3DRMWrap_QueryInterface,
    t_IDirect3DRMWrap_AddRef,
    t_IDirect3DRMWrap_Release,
    t_IDirect3DRMWrap_Clone,
    t_IDirect3DRMWrap_AddDestroyCallback,
    t_IDirect3DRMWrap_DeleteDestroyCallback,
    t_IDirect3DRMWrap_SetAppData,
    t_IDirect3DRMWrap_GetAppData,
    t_IDirect3DRMWrap_SetName,
    t_IDirect3DRMWrap_GetName,
    t_IDirect3DRMWrap_GetClassName,
    t_IDirect3DRMWrap_Init,
    t_IDirect3DRMWrap_Apply,
    t_IDirect3DRMWrap_ApplyRelative,
};

/* The vtable of IDirect3DRMMaterial. */
static const IDirect3DRMMaterialVtbl IDirect3DRMMaterial_vtbl = {
    t_IDirect3DRMMaterial_QueryInterface,
    t_IDirect3DRMMaterial_AddRef,
    t_IDirect3DRMMaterial_Release,
    t_IDirect3DRMMaterial_Clone,
    t_IDirect3DRMMaterial_AddDestroyCallback,
    t_IDirect3DRMMaterial_DeleteDestroyCallback,
    t_IDirect3DRMMaterial_SetAppData,
    t_IDirect3DRMMaterial_GetAppData,
    t_IDirect3DRMMaterial_SetName,
    t_IDirect3DRMMaterial_GetName,
    t_IDirect3DRMMaterial_GetClassName,
    t_IDirect3DRMMaterial_SetPower,
    t_IDirect3DRMMaterial_SetSpecular,
    t_IDirect3DRMMaterial_SetEmissive,
    t_IDirect3DRMMaterial_GetPower,
    t_IDirect3DRMMaterial_GetSpecular,
    t_IDirect3DRMMaterial_GetEmissive,
};

/* The vtable of IDirect3DRMMaterial2. */
static const IDirect3DRMMaterial2Vtbl IDirect3DRMMaterial2_vtbl = {
    t_IDirect3DRMMaterial2_QueryInterface,
    t_IDirect3DRMMaterial2_AddRef,
    t_IDirect3DRMMaterial2_Release,
    t_IDirect3DRMMaterial2_Clone,
    t_IDirect3DRMMaterial2_AddDestroyCallback,
    t_IDirect3DRMMaterial2_DeleteDestroyCallback,
    t_IDirect3DRMMaterial2_SetAppData,
    t_IDirect3DRMMaterial2_GetAppData,
    t_IDirect3DRMMaterial2_SetName,
    t_IDirect3DRMMaterial2_GetName,
    t_IDirect3DRMMaterial2_GetClassName,
    t_IDirect3DRMMaterial2_SetPower,
    t_IDirect3DRMMaterial2_SetSpecular,
    t_IDirect3DRMMaterial2_SetEmissive,
    t_IDirect3DRMMaterial2_GetPower,
    t_IDirect3DRMMaterial2_GetSpecular,
    t_IDirect3DRMMaterial2_GetEmissive,
    t_IDirect3DRMMaterial2_GetAmbient,
    t_IDirect3DRMMaterial2_SetAmbient,
};

/* The vtable of IDirect3DRMAnimation. */
static const IDirect3DRMAnimationVtbl IDirect3DRMAnimation_vtbl = {
    t_IDirect3DRMAnimation_QueryInterface,
    t_IDirect3DRMAnimation_AddRef,
    t_IDirect3DRMAnimation_Release,
    t_IDirect3DRMAnimation_Clone,
    t_IDirect3DRMAnimation_AddDestroyCallback,
    t_IDirect3DRMAnimation_DeleteDestroyCallback,
    t_IDirect3DRMAnimation_SetAppData,
    t_IDirect3DRMAnimation_GetAppData,
    t_IDirect3DRMAnimation_SetName,
    t_IDirect3DRMAnimation_GetName,
    t_IDirect3DRMAnimation_GetClassName,
    t_IDirect3DRMAnimation_SetOptions,
    t_IDirect3DRMAnimation_AddRotateKey,
    t_IDirect3DRMAnimation_AddPositionKey,
    t_IDirect3DRMAnimation_AddScaleKey,
    t_IDirect3DRMAnimation_DeleteKey,
    t_IDirect3DRMAnimation_SetFrame,
    t_IDirect3DRMAnimation_SetTime,
    t_IDirect3DRMAnimation_GetOptions,
};

/* The vtable of IDirect3DRMAnimation2. */
static const IDirect3DRMAnimation2Vtbl IDirect3DRMAnimation2_vtbl = {
    t_IDirect3DRMAnimation2_QueryInterface,
    t_IDirect3DRMAnimation2_AddRef,
    t_IDirect3DRMAnimation2_Release,
    t_IDirect3DRMAnimation2_Clone,
    t_IDirect3DRMAnimation2_AddDestroyCallback,
    t_IDirect3DRMAnimation2_DeleteDestroyCallback,
    t_IDirect3DRMAnimation2_SetAppData,
    t_IDirect3DRMAnimation2_GetAppData,
    t_IDirect3DRMAnimation2_SetName,
    t_IDirect3DRMAnimation2_GetName,
    t_IDirect3DRMAnimation2_GetClassName,
    t_IDirect3DRMAnimation2_SetOptions,
    t_IDirect3DRMAnimation2_AddRotateKey,
    t_IDirect3DRMAnimation2_AddPositionKey,
    t_IDirect3DRMAnimation2_AddScaleKey,
    t_IDirect3DRMAnimation2_DeleteKey,
    t_IDirect3DRMAnimation2_SetFrame,
    t_IDirect3DRMAnimation2_SetTime,
    t_IDirect3DRMAnimation2_GetOptions,
    t_IDirect3DRMAnimation2_GetFrame,
    t_IDirect3DRMAnimation2_DeleteKeyByID,
    t_IDirect3DRMAnimation2_AddKey,
    t_IDirect3DRMAnimation2_ModifyKey,
    t_IDirect3DRMAnimation2_GetKeys,
};

/* The vtable of IDirect3DRMAnimationSet. */
static const IDirect3DRMAnimationSetVtbl IDirect3DRMAnimationSet_vtbl = {
    t_IDirect3DRMAnimationSet_QueryInterface,
    t_IDirect3DRMAnimationSet_AddRef,
    t_IDirect3DRMAnimationSet_Release,
    t_IDirect3DRMAnimationSet_Clone,
    t_IDirect3DRMAnimationSet_AddDestroyCallback,
    t_IDirect3DRMAnimationSet_DeleteDestroyCallback,
    t_IDirect3DRMAnimationSet_SetAppData,
    t_IDirect3DRMAnimationSet_GetAppData,
    t_IDirect3DRMAnimationSet_SetName,
    t_IDirect3DRMAnimationSet_GetName,
    t_IDirect3DRMAnimationSet_GetClassName,
    t_IDirect3DRMAnimationSet_AddAnimation,
    t_IDirect3DRMAnimationSet_Load,
    t_IDirect3DRMAnimationSet_DeleteAnimation,
    t_IDirect3DRMAnimationSet_SetTime,
};

/* The vtable of IDirect3DRMAnimationSet2. */
static const IDirect3DRMAnimationSet2Vtbl IDirect3DRMAnimationSet2_vtbl = {
    t_IDirect3DRMAnimationSet2_QueryInterface,
    t_IDirect3DRMAnimationSet2_AddRef,
    t_IDirect3DRMAnimationSet2_Release,
    t_IDirect3DRMAnimationSet2_Clone,
    t_IDirect3DRMAnimationSet2_AddDestroyCallback,
    t_IDirect3DRMAnimationSet2_DeleteDestroyCallback,
    t_IDirect3DRMAnimationSet2_SetAppData,
    t_IDirect3DRMAnimationSet2_GetAppData,
    t_IDirect3DRMAnimationSet2_SetName,
    t_IDirect3DRMAnimationSet2_GetName,
    t_IDirect3DRMAnimationSet2_GetClassName,
    t_IDirect3DRMAnimationSet2_AddAnimation,
    t_IDirect3DRMAnimationSet2_Load,
    t_IDirect3DRMAnimationSet2_DeleteAnimation,
    t_IDirect3DRMAnimationSet2_SetTime,
    t_IDirect3DRMAnimationSet2_GetAnimations,
};

/* The vtable of IDirect3DRMUserVisual. */
static const IDirect3DRMUserVisualVtbl IDirect3DRMUserVisual_vtbl = {
    t_IDirect3DRMUserVisual_QueryInterface,
    t_IDirect3DRMUserVisual_AddRef,
    t_IDirect3DRMUserVisual_Release,
    t_IDirect3DRMUserVisual_Clone,
    t_IDirect3DRMUserVisual_AddDestroyCallback,
    t_IDirect3DRMUserVisual_DeleteDestroyCallback,
    t_IDirect3DRMUserVisual_SetAppData,
    t_IDirect3DRMUserVisual_GetAppData,
    t_IDirect3DRMUserVisual_SetName,
    t_IDirect3DRMUserVisual_GetName,
    t_IDirect3DRMUserVisual_GetClassName,
    t_IDirect3DRMUserVisual_Init,
};

/* The vtable of IDirect3DRMShadow. */
static const IDirect3DRMShadowVtbl IDirect3DRMShadow_vtbl = {
    t_IDirect3DRMShadow_QueryInterface,
    t_IDirect3DRMShadow_AddRef,
    t_IDirect3DRMShadow_Release,
    t_IDirect3DRMShadow_Clone,
    t_IDirect3DRMShadow_AddDestroyCallback,
    t_IDirect3DRMShadow_DeleteDestroyCallback,
    t_IDirect3DRMShadow_SetAppData,
    t_IDirect3DRMShadow_GetAppData,
    t_IDirect3DRMShadow_SetName,
    t_IDirect3DRMShadow_GetName,
    t_IDirect3DRMShadow_GetClassName,
    t_IDirect3DRMShadow_Init,
};

/* The vtable of IDirect3DRMShadow2. */
static const IDirect3DRMShadow2Vtbl IDirect3DRMShadow2_vtbl = {
    t_IDirect3DRMShadow2_QueryInterface,
    t_IDirect3DRMShadow2_AddRef,
    t_IDirect3DRMShadow2_Release,
    t_IDirect3DRMShadow2_Clone,
    t_IDirect3DRMShadow2_AddDestroyCallback,
    t_IDirect3DRMShadow2_DeleteDestroyCallback,
    t_IDirect3DRMShadow2_SetAppData,
    t_IDirect3DRMShadow2_GetAppData,
    t_IDirect3DRMShadow2_SetName,
    t_IDirect3DRMShadow2_GetName,
    t_IDirect3DRMShadow2_GetClassName,
    t_IDirect3DRMShadow2_Init,
    t_IDirect3DRMShadow2_GetVisual,
    t_IDirect3DRMShadow2_SetVisual,
    t_IDirect3DRMShadow2_GetLight,
    t_IDirect3DRMShadow2_SetLight,
    t_IDirect3DRMShadow2_GetPlane,
    t_IDirect3DRMShadow2_SetPlane,
    t_IDirect3DRMShadow2_GetOptions,
    t_IDirect3DRMShadow2_SetOptions,
};

/* The vtable of IDirect3DRMClippedVisual. */
static const IDirect3DRMClippedVisualVtbl IDirect3DRMClippedVisual_vtbl = {
    t_IDirect3DRMClippedVisual_QueryInterface,
    t_IDirect3DRMClippedVisual_AddRef,
    t_IDirect3DRMClippedVisual_Release,
    t_IDirect3DRMClippedVisual_Clone,
    t_IDirect3DRMClippedVisual_AddDestroyCallback,
    t_IDirect3DRMClippedVisual_DeleteDestroyCallback,
    t_IDirect3DRMClippedVisual_SetAppData,
    t_IDirect3DRMClippedVisual_GetAppData,
    t_IDirect3DRMClippedVisual_SetName,
    t_IDirect3DRMClippedVisual_GetName,
    t_IDirect3DRMClippedVisual_GetClassName,
    t_IDirect3DRMClippedVisual_Init,
    t_IDirect3DRMClippedVisual_AddPlane,
    t_IDirect3DRMClippedVisual_DeletePlane,
    t_IDirect3DRMClippedVisual_GetPlaneIDs,
    t_IDirect3DRMClippedVisual_GetPlane,
    t_IDirect3DRMClippedVisual_SetPlane,
};

/* The vtable of IDirect3DRMProgressiveMesh. */
static const IDirect3DRMProgressiveMeshVtbl IDirect3DRMProgressiveMesh_vtbl = {
    t_IDirect3DRMProgressiveMesh_QueryInterface,
    t_IDirect3DRMProgressiveMesh_AddRef,
    t_IDirect3DRMProgressiveMesh_Release,
    t_IDirect3DRMProgressiveMesh_Clone,
    t_IDirect3DRMProgressiveMesh_AddDestroyCallback,
    t_IDirect3DRMProgressiveMesh_DeleteDestroyCallback,
    t_IDirect3DRMProgressiveMesh_SetAppData,
    t_IDirect3DRMProgressiveMesh_GetAppData,
    t_IDirect3DRMProgressiveMesh_SetName,
    t_IDirect3DRMProgressiveMesh_GetName,
    t_IDirect3DRMProgressiveMesh_GetClassName,
    t_IDirect3DRMProgressiveMesh_Load,
    t_IDirect3DRMProgressiveMesh_GetLoadStatus,
    t_IDirect3DRMProgressiveMesh_SetMinRenderDetail,
    t_IDirect3DRMProgressiveMesh_Abort,
    t_IDirect3DRMProgressiveMesh_GetFaceDetail,
    t_IDirect3DRMProgressiveMesh_GetVertexDetail,
    t_IDirect3DRMProgressiveMesh_SetFaceDetail,
    t_IDirect3DRMProgressiveMesh_SetVertexDetail,
    t_IDirect3DRMProgressiveMesh_GetFaceDetailRange,
    t_IDirect3DRMProgressiveMesh_GetVertexDetailRange,
    t_IDirect3DRMProgressiveMesh_GetDetail,
    t_IDirect3DRMProgressiveMesh_SetDetail,
    t_IDirect3DRMProgressiveMesh_RegisterEvents,
    t_IDirect3DRMProgressiveMesh_CreateMesh,
    t_IDirect3DRMProgressiveMesh_Duplicate,
    t_IDirect3DRMProgressiveMesh_GetBox,
    t_IDirect3DRMProgressiveMesh_SetQuality,
    t_IDirect3DRMProgressiveMesh_GetQuality,
};

/* The vtable of IDirect3DRMInterpolator. */
static const IDirect3DRMInterpolatorVtbl IDirect3DRMInterpolator_vtbl = {
    t_IDirect3DRMInterpolator_QueryInterface,
    t_IDirect3DRMInterpolator_AddRef,
    t_IDirect3DRMInterpolator_Release,
    t_IDirect3DRMInterpolator_Clone,
    t_IDirect3DRMInterpolator_AddDestroyCallback,
    t_IDirect3DRMInterpolator_DeleteDestroyCallback,
    t_IDirect3DRMInterpolator_SetAppData,
    t_IDirect3DRMInterpolator_GetAppData,
    t_IDirect3DRMInterpolator_SetName,
    t_IDirect3DRMInterpolator_GetName,
    t_IDirect3DRMInterpolator_GetClassName,
    t_IDirect3DRMInterpolator_AttachObject,
    t_IDirect3DRMInterpolator_GetAttachedObjects,
    t_IDirect3DRMInterpolator_DetachObject,
    t_IDirect3DRMInterpolator_SetIndex,
    t_IDirect3DRMInterpolator_GetIndex,
    t_IDirect3DRMInterpolator_Interpolate,
};

/* The vtable of IDirect3DRMViewport of an interpolator. */
static const IDirect3DRMViewportVtbl k_IDirect3DRMViewport_vtbl = {
    k_IDirect3DRMViewport_QueryInterface,
    k_IDirect3DRMViewport_AddRef,
    k_IDirect3DRMViewport_Release,
    k_IDirect3DRMViewport_Clone,
    k_IDirect3DRMViewport_AddDestroyCallback,
    k_IDirect3DRMViewport_DeleteDestroyCallback,
    k_IDirect3DRMViewport_SetAppData,
    k_IDirect3DRMViewport_GetAppData,
    k_IDirect3DRMViewport_SetName,
    k_IDirect3DRMViewport_GetName,
    k_IDirect3DRMViewport_GetClassName,
    k_IDirect3DRMViewport_Init,
    k_IDirect3DRMViewport_Clear,
    k_IDirect3DRMViewport_Render,
    k_IDirect3DRMViewport_SetFront,
    k_IDirect3DRMViewport_SetBack,
    k_IDirect3DRMViewport_SetField,
    k_IDirect3DRMViewport_SetUniformScaling,
    k_IDirect3DRMViewport_SetCamera,
    k_IDirect3DRMViewport_SetProjection,
    k_IDirect3DRMViewport_Transform,
    k_IDirect3DRMViewport_InverseTransform,
    k_IDirect3DRMViewport_Configure,
    k_IDirect3DRMViewport_ForceUpdate,
    k_IDirect3DRMViewport_SetPlane,
    k_IDirect3DRMViewport_GetCamera,
    k_IDirect3DRMViewport_GetDevice,
    k_IDirect3DRMViewport_GetPlane,
    k_IDirect3DRMViewport_Pick,
    k_IDirect3DRMViewport_GetUniformScaling,
    k_IDirect3DRMViewport_GetX,
    k_IDirect3DRMViewport_GetY,
    k_IDirect3DRMViewport_GetWidth,
    k_IDirect3DRMViewport_GetHeight,
    k_IDirect3DRMViewport_GetField,
    k_IDirect3DRMViewport_GetBack,
    k_IDirect3DRMViewport_GetFront,
    k_IDirect3DRMViewport_GetProjection,
    k_IDirect3DRMViewport_GetDirect3DViewport,
};

/* The vtable of IDirect3DRMViewport2 of an interpolator. */
static const IDirect3DRMViewport2Vtbl k_IDirect3DRMViewport2_vtbl = {
    k_IDirect3DRMViewport2_QueryInterface,
    k_IDirect3DRMViewport2_AddRef,
    k_IDirect3DRMViewport2_Release,
    k_IDirect3DRMViewport2_Clone,
    k_IDirect3DRMViewport2_AddDestroyCallback,
    k_IDirect3DRMViewport2_DeleteDestroyCallback,
    k_IDirect3DRMViewport2_SetAppData,
    k_IDirect3DRMViewport2_GetAppData,
    k_IDirect3DRMViewport2_SetName,
    k_IDirect3DRMViewport2_GetName,
    k_IDirect3DRMViewport2_GetClassName,
    k_IDirect3DRMViewport2_Init,
    k_IDirect3DRMViewport2_Clear,
    k_IDirect3DRMViewport2_Render,
    k_IDirect3DRMViewport2_SetFront,
    k_IDirect3DRMViewport2_SetBack,
    k_IDirect3DRMViewport2_SetField,
    k_IDirect3DRMViewport2_SetUniformScaling,
    k_IDirect3DRMViewport2_SetCamera,
    k_IDirect3DRMViewport2_SetProjection,
    k_IDirect3DRMViewport2_Transform,
    k_IDirect3DRMViewport2_InverseTransform,
    k_IDirect3DRMViewport2_Configure,
    k_IDirect3DRMViewport2_ForceUpdate,
    k_IDirect3DRMViewport2_SetPlane,
    k_IDirect3DRMViewport2_GetCamera,
    k_IDirect3DRMViewport2_GetDevice,
    k_IDirect3DRMViewport2_GetPlane,
    k_IDirect3DRMViewport2_Pick,
    k_IDirect3DRMViewport2_GetUniformScaling,
    k_IDirect3DRMViewport2_GetX,
    k_IDirect3DRMViewport2_GetY,
    k_IDirect3DRMViewport2_GetWidth,
    k_IDirect3DRMViewport2_GetHeight,
    k_IDirect3DRMViewport2_GetField,
    k_IDirect3DRMViewport2_GetBack,
    k_IDirect3DRMViewport2_GetFront,
    k_IDirect3DRMViewport2_GetProjection,
    k_IDirect3DRMViewport2_GetDirect3DViewport,
};

/* The vtable of IDirect3DRMFrame of an interpolator. */
static const IDirect3DRMFrameVtbl k_IDirect3DRMFrame_vtbl = {
    k_IDirect3DRMFrame_QueryInterface,
    k_IDirect3DRMFrame_AddRef,
    k_IDirect3DRMFrame_Release,
    k_IDirect3DRMFrame_Clone,
    k_IDirect3DRMFrame_AddDestroyCallback,
    k_IDirect3DRMFrame_DeleteDestroyCallback,
    k_IDirect3DRMFrame_SetAppData,
    k_IDirect3DRMFrame_GetAppData,
    k_IDirect3DRMFrame_SetName,
    k_IDirect3DRMFrame_GetName,
    k_IDirect3DRMFrame_GetClassName,
    k_IDirect3DRMFrame_AddChild,
    k_IDirect3DRMFrame_AddLight,
    k_IDirect3DRMFrame_AddMoveCallback,
    k_IDirect3DRMFrame_AddTransform,
    k_IDirect3DRMFrame_AddTranslation,
    k_IDirect3DRMFrame_AddScale,
    k_IDirect3DRMFrame_AddRotation,
    k_IDirect3DRMFrame_AddVisual,
    k_IDirect3DRMFrame_GetChildren,
    k_IDirect3DRMFrame_GetColor,
    k_IDirect3DRMFrame_GetLights,
    k_IDirect3DRMFrame_GetMaterialMode,
    k_IDirect3DRMFrame_GetParent,
    k_IDirect3DRMFrame_GetPosition,
    k_IDirect3DRMFrame_GetRotation,
    k_IDirect3DRMFrame_GetScene,
    k_IDirect3DRMFrame_GetSortMode,
    k_IDirect3DRMFrame_GetTexture,
    k_IDirect3DRMFrame_GetTransform,
    k_IDirect3DRMFrame_GetVelocity,
    k_IDirect3DRMFrame_GetOrientation,
    k_IDirect3DRMFrame_GetVisuals,
    k_IDirect3DRMFrame_GetTextureTopology,
    k_IDirect3DRMFrame_InverseTransform,
    k_IDirect3DRMFrame_Load,
    k_IDirect3DRMFrame_LookAt,
    k_IDirect3DRMFrame_Move,
    k_IDirect3DRMFrame_DeleteChild,
    k_IDirect3DRMFrame_DeleteLight,
    k_IDirect3DRMFrame_DeleteMoveCallback,
    k_IDirect3DRMFrame_DeleteVisual,
    k_IDirect3DRMFrame_GetSceneBackground,
    k_IDirect3DRMFrame_GetSceneBackgroundDepth,
    k_IDirect3DRMFrame_GetSceneFogColor,
    k_IDirect3DRMFrame_GetSceneFogEnable,
    k_IDirect3DRMFrame_GetSceneFogMode,
    k_IDirect3DRMFrame_GetSceneFogParams,
    k_IDirect3DRMFrame_SetSceneBackground,
    k_IDirect3DRMFrame_SetSceneBackgroundRGB,
    k_IDirect3DRMFrame_SetSceneBackgroundDepth,
    k_IDirect3DRMFrame_SetSceneBackgroundImage,
    k_IDirect3DRMFrame_SetSceneFogEnable,
    k_IDirect3DRMFrame_SetSceneFogColor,
    k_IDirect3DRMFrame_SetSceneFogMode,
    k_IDirect3DRMFrame_SetSceneFogParams,
    k_IDirect3DRMFrame_SetColor,
    k_IDirect3DRMFrame_SetColorRGB,
    k_IDirect3DRMFrame_GetZbufferMode,
    k_IDirect3DRMFrame_SetMaterialMode,
    k_IDirect3DRMFrame_SetOrientation,
    k_IDirect3DRMFrame_SetPosition,
    k_IDirect3DRMFrame_SetRotation,
    k_IDirect3DRMFrame_SetSortMode,
    k_IDirect3DRMFrame_SetTexture,
    k_IDirect3DRMFrame_SetTextureTopology,
    k_IDirect3DRMFrame_SetVelocity,
    k_IDirect3DRMFrame_SetZbufferMode,
    k_IDirect3DRMFrame_Transform,
};

/* The vtable of IDirect3DRMFrame2 of an interpolator. */
static const IDirect3DRMFrame2Vtbl k_IDirect3DRMFrame2_vtbl = {
    k_IDirect3DRMFrame2_QueryInterface,
    k_IDirect3DRMFrame2_AddRef,
    k_IDirect3DRMFrame2_Release,
    k_IDirect3DRMFrame2_Clone,
    k_IDirect3DRMFrame2_AddDestroyCallback,
    k_IDirect3DRMFrame2_DeleteDestroyCallback,
    k_IDirect3DRMFrame2_SetAppData,
    k_IDirect3DRMFrame2_GetAppData,
    k_IDirect3DRMFrame2_SetName,
    k_IDirect3DRMFrame2_GetName,
    k_IDirect3DRMFrame2_GetClassName,
    k_IDirect3DRMFrame2_AddChild,
    k_IDirect3DRMFrame2_AddLight,
    k_IDirect3DRMFrame2_AddMoveCallback,
    k_IDirect3DRMFrame2_AddTransform,
    k_IDirect3DRMFrame2_AddTranslation,
    k_IDirect3DRMFrame2_AddScale,
    k_IDirect3DRMFrame2_AddRotation,
    k_IDirect3DRMFrame2_AddVisual,
    k_IDirect3DRMFrame2_GetChildren,
    k_IDirect3DRMFrame2_GetColor,
    k_IDirect3DRMFrame2_GetLights,
    k_IDirect3DRMFrame2_GetMaterialMode,
    k_IDirect3DRMFrame2_GetParent,
    k_IDirect3DRMFrame2_GetPosition,
    k_IDirect3DRMFrame2_GetRotation,
    k_IDirect3DRMFrame2_GetScene,
    k_IDirect3DRMFrame2_GetSortMode,
    k_IDirect3DRMFrame2_GetTexture,
    k_IDirect3DRMFrame2_GetTransform,
    k_IDirect3DRMFrame2_GetVelocity,
    k_IDirect3DRMFrame2_GetOrientation,
    k_IDirect3DRMFrame2_GetVisuals,
    k_IDirect3DRMFrame2_GetTextureTopology,
    k_IDirect3DRMFrame2_InverseTransform,
    k_IDirect3DRMFrame2_Load,
    k_IDirect3DRMFrame2_LookAt,
    k_IDirect3DRMFrame2_Move,
    k_IDirect3DRMFrame2_DeleteChild,
    k_IDirect3DRMFrame2_DeleteLight,
    k_IDirect3DRMFrame2_DeleteMoveCallback,
    k_IDirect3DRMFrame2_DeleteVisual,
    k_IDirect3DRMFrame2_GetSceneBackground,
    k_IDirect3DRMFrame2_GetSceneBackgroundDepth,
    k_IDirect3DRMFrame2_GetSceneFogColor,
    k_IDirect3DRMFrame2_GetSceneFogEnable,
    k_IDirect3DRMFrame2_GetSceneFogMode,
    k_IDirect3DRMFrame2_GetSceneFogParams,
    k_IDirect3DRMFrame2_SetSceneBackground,
    k_IDirect3DRMFrame2_SetSceneBackgroundRGB,
    k_IDirect3DRMFrame2_SetSceneBackgroundDepth,
    k_IDirect3DRMFrame2_SetSceneBackgroundImage,
    k_IDirect3DRMFrame2_SetSceneFogEnable,
    k_IDirect3DRMFrame2_SetSceneFogColor,
    k_IDirect3DRMFrame2_SetSceneFogMode,
    k_IDirect3DRMFrame2_SetSceneFogParams,
    k_IDirect3DRMFrame2_SetColor,
    k_IDirect3DRMFrame2_SetColorRGB,
    k_IDirect3DRMFrame2_GetZbufferMode,
    k_IDirect3DRMFrame2_SetMaterialMode,
    k_IDirect3DRMFrame2_SetOrientation,
    k_IDirect3DRMFrame2_SetPosition,
    k_IDirect3DRMFrame2_SetRotation,
    k_IDirect3DRMFrame2_SetSortMode,
    k_IDirect3DRMFrame2_SetTexture,
    k_IDirect3DRMFrame2_SetTextureTopology,
    k_IDirect3DRMFrame2_SetVelocity,
    k_IDirect3DRMFrame2_SetZbufferMode,
    k_IDirect3DRMFrame2_Transform,
    k_IDirect3DRMFrame2_AddMoveCallback2,
    k_IDirect3DRMFrame2_GetBox,
    k_IDirect3DRMFrame2_GetBoxEnable,
    k_IDirect3DRMFrame2_GetAxes,
    k_IDirect3DRMFrame2_GetMaterial,
    k_IDirect3DRMFrame2_GetInheritAxes,
    k_IDirect3DRMFrame2_GetHierarchyBox,
    k_IDirect3DRMFrame2_SetBox,
    k_IDirect3DRMFrame2_SetBoxEnable,
    k_IDirect3DRMFrame2_SetAxes,
    k_IDirect3DRMFrame2_SetInheritAxes,
    k_IDirect3DRMFrame2_SetMaterial,
    k_IDirect3DRMFrame2_SetQuaternion,
    k_IDirect3DRMFrame2_RayPick,
    k_IDirect3DRMFrame2_Save,
};

/* The vtable of IDirect3DRMFrame3 of an interpolator. */
static const IDirect3DRMFrame3Vtbl k_IDirect3DRMFrame3_vtbl = {
    k_IDirect3DRMFrame3_QueryInterface,
    k_IDirect3DRMFrame3_AddRef,
    k_IDirect3DRMFrame3_Release,
    k_IDirect3DRMFrame3_Clone,
    k_IDirect3DRMFrame3_AddDestroyCallback,
    k_IDirect3DRMFrame3_DeleteDestroyCallback,
    k_IDirect3DRMFrame3_SetAppData,
    k_IDirect3DRMFrame3_GetAppData,
    k_IDirect3DRMFrame3_SetName,
    k_IDirect3DRMFrame3_GetName,
    k_IDirect3DRMFrame3_GetClassName,
    k_IDirect3DRMFrame3_AddChild,
    k_IDirect3DRMFrame3_AddLight,
    k_IDirect3DRMFrame3_AddMoveCallback,
    k_IDirect3DRMFrame3_AddTransform,
    k_IDirect3DRMFrame3_AddTranslation,
    k_IDirect3DRMFrame3_AddScale,
    k_IDirect3DRMFrame3_AddRotation,
    k_IDirect3DRMFrame3_AddVisual,
    k_IDirect3DRMFrame3_GetChildren,
    k_IDirect3DRMFrame3_GetColor,
    k_IDirect3DRMFrame3_GetLights,
    k_IDirect3DRMFrame3_GetMaterialMode,
    k_IDirect3DRMFrame3_GetParent,
    k_IDirect3DRMFrame3_GetPosition,
    k_IDirect3DRMFrame3_GetRotation,
    k_IDirect3DRMFrame3_GetScene,
    k_IDirect3DRMFrame3_GetSortMode,
    k_IDirect3DRMFrame3_GetTexture,
    k_IDirect3DRMFrame3_GetTransform,
    k_IDirect3DRMFrame3_GetVelocity,
    k_IDirect3DRMFrame3_GetOrientation,
    k_IDirect3DRMFrame3_GetVisuals,
    k_IDirect3DRMFrame3_InverseTransform,
    k_IDirect3DRMFrame3_Load,
    k_IDirect3DRMFrame3_LookAt,
    k_IDirect3DRMFrame3_Move,
    k_IDirect3DRMFrame3_DeleteChild,
    k_IDirect3DRMFrame3_DeleteLight,
    k_IDirect3DRMFrame3_DeleteMoveCallback,
    k_IDirect3DRMFrame3_DeleteVisual,
    k_IDirect3DRMFrame3_GetSceneBackground,
    k_IDirect3DRMFrame3_GetSceneBackgroundDepth,
    k_IDirect3DRMFrame3_GetSceneFogColor,
    k_IDirect3DRMFrame3_GetSceneFogEnable,
    k_IDirect3DRMFrame3_GetSceneFogMode,
    k_IDirect3DRMFrame3_GetSceneFogParams,
    k_IDirect3DRMFrame3_SetSceneBackground,
    k_IDirect3DRMFrame3_SetSceneBackgroundRGB,
    k_IDirect3DRMFrame3_SetSceneBackgroundDepth,
    k_IDirect3DRMFrame3_SetSceneBackgroundImage,
    k_IDirect3DRMFrame3_SetSceneFogEnable,
    k_IDirect3DRMFrame3_SetSceneFogColor,
    k_IDirect3DRMFrame3_SetSceneFogMode,
    k_IDirect3DRMFrame3_SetSceneFogParams,
    k_IDirect3DRMFrame3_SetColor,
    k_IDirect3DRMFrame3_SetColorRGB,
    k_IDirect3DRMFrame3_GetZbufferMode,
    k_IDirect3DRMFrame3_SetMaterialMode,
    k_IDirect3DRMFrame3_SetOrientation,
    k_IDirect3DRMFrame3_SetPosition,
    k_IDirect3DRMFrame3_SetRotation,
    k_IDirect3DRMFrame3_SetSortMode,
    k_IDirect3DRMFrame3_SetTexture,
    k_IDirect3DRMFrame3_SetVelocity,
    k_IDirect3DRMFrame3_SetZbufferMode,
    k_IDirect3DRMFrame3_Transform,
    k_IDirect3DRMFrame3_GetBox,
    k_IDirect3DRMFrame3_GetBoxEnable,
    k_IDirect3DRMFrame3_GetAxes,
    k_IDirect3DRMFrame3_GetMaterial,
    k_IDirect3DRMFrame3_GetInheritAxes,
    k_IDirect3DRMFrame3_GetHierarchyBox,
    k_IDirect3DRMFrame3_SetBox,
    k_IDirect3DRMFrame3_SetBoxEnable,
    k_IDirect3DRMFrame3_SetAxes,
    k_IDirect3DRMFrame3_SetInheritAxes,
    k_IDirect3DRMFrame3_SetMaterial,
    k_IDirect3DRMFrame3_SetQuaternion,
    k_IDirect3DRMFrame3_RayPick,
    k_IDirect3DRMFrame3_Save,
    k_IDirect3DRMFrame3_TransformVectors,
    k_IDirect3DRMFrame3_InverseTransformVectors,
    k_IDirect3DRMFrame3_SetTraversalOptions,
    k_IDirect3DRMFrame3_GetTraversalOptions,
    k_IDirect3DRMFrame3_SetSceneFogMethod,
    k_IDirect3DRMFrame3_GetSceneFogMethod,
    k_IDirect3DRMFrame3_SetMaterialOverride,
    k_IDirect3DRMFrame3_GetMaterialOverride,
};

/* The vtable of IDirect3DRMMesh of an interpolator. */
static const IDirect3DRMMeshVtbl k_IDirect3DRMMesh_vtbl = {
    k_IDirect3DRMMesh_QueryInterface,
    k_IDirect3DRMMesh_AddRef,
    k_IDirect3DRMMesh_Release,
    k_IDirect3DRMMesh_Clone,
    k_IDirect3DRMMesh_AddDestroyCallback,
    k_IDirect3DRMMesh_DeleteDestroyCallback,
    k_IDirect3DRMMesh_SetAppData,
    k_IDirect3DRMMesh_GetAppData,
    k_IDirect3DRMMesh_SetName,
    k_IDirect3DRMMesh_GetName,
    k_IDirect3DRMMesh_GetClassName,
    k_IDirect3DRMMesh_Scale,
    k_IDirect3DRMMesh_Translate,
    k_IDirect3DRMMesh_GetBox,
    k_IDirect3DRMMesh_AddGroup,
    k_IDirect3DRMMesh_SetVertices,
    k_IDirect3DRMMesh_SetGroupColor,
    k_IDirect3DRMMesh_SetGroupColorRGB,
    k_IDirect3DRMMesh_SetGroupMapping,
    k_IDirect3DRMMesh_SetGroupQuality,
    k_IDirect3DRMMesh_SetGroupMaterial,
    k_IDirect3DRMMesh_SetGroupTexture,
    k_IDirect3DRMMesh_GetGroupCount,
    k_IDirect3DRMMesh_GetGroup,
    k_IDirect3DRMMesh_GetVertices,
    k_IDirect3DRMMesh_GetGroupColor,
    k_IDirect3DRMMesh_GetGroupMapping,
    k_IDirect3DRMMesh_GetGroupQuality,
    k_IDirect3DRMMesh_GetGroupMaterial,
    k_IDirect3DRMMesh_GetGroupTexture,
};

/* The vtable of IDirect3DRMLight of an interpolator. */
static const IDirect3DRMLightVtbl k_IDirect3DRMLight_vtbl = {
    k_IDirect3DRMLight_QueryInterface,
    k_IDirect3DRMLight_AddRef,
    k_IDirect3DRMLight_Release,
    k_IDirect3DRMLight_Clone,
    k_IDirect3DRMLight_AddDestroyCallback,
    k_IDirect3DRMLight_DeleteDestroyCallback,
    k_IDirect3DRMLight_SetAppData,
    k_IDirect3DRMLight_GetAppData,
    k_IDirect3DRMLight_SetName,
    k_IDirect3DRMLight_GetName,
    k_IDirect3DRMLight_GetClassName,
    k_IDirect3DRMLight_SetType,
    k_IDirect3DRMLight_SetColor,
    k_IDirect3DRMLight_SetColorRGB,
    k_IDirect3DRMLight_SetRange,
    k_IDirect3DRMLight_SetUmbra,
    k_IDirect3DRMLight_SetPenumbra,
    k_IDirect3DRMLight_SetConstantAttenuation,
    k_IDirect3DRMLight_SetLinearAttenuation,
    k_IDirect3DRMLight_SetQuadraticAttenuation,
    k_IDirect3DRMLight_GetRange,
    k_IDirect3DRMLight_GetUmbra,
    k_IDirect3DRMLight_GetPenumbra,
    k_IDirect3DRMLight_GetConstantAttenuation,
    k_IDirect3DRMLight_GetLinearAttenuation,
    k_IDirect3DRMLight_GetQuadraticAttenuation,
    k_IDirect3DRMLight_GetColor,
    k_IDirect3DRMLight_GetType,
    k_IDirect3DRMLight_SetEnableFrame,
    k_IDirect3DRMLight_GetEnableFrame,
};

/* The vtable of IDirect3DRMMaterial of an interpolator. */
static const IDirect3DRMMaterialVtbl k_IDirect3DRMMaterial_vtbl = {
    k_IDirect3DRMMaterial_QueryInterface,
    k_IDirect3DRMMaterial_AddRef,
    k_IDirect3DRMMaterial_Release,
    k_IDirect3DRMMaterial_Clone,
    k_IDirect3DRMMaterial_AddDestroyCallback,
    k_IDirect3DRMMaterial_DeleteDestroyCallback,
    k_IDirect3DRMMaterial_SetAppData,
    k_IDirect3DRMMaterial_GetAppData,
    k_IDirect3DRMMaterial_SetName,
    k_IDirect3DRMMaterial_GetName,
    k_IDirect3DRMMaterial_GetClassName,
    k_IDirect3DRMMaterial_SetPower,
    k_IDirect3DRMMaterial_SetSpecular,
    k_IDirect3DRMMaterial_SetEmissive,
    k_IDirect3DRMMaterial_GetPower,
    k_IDirect3DRMMaterial_GetSpecular,
    k_IDirect3DRMMaterial_GetEmissive,
};

/* The vtable of IDirect3DRMMaterial2 of an interpolator. */
static const IDirect3DRMMaterial2Vtbl k_IDirect3DRMMaterial2_vtbl = {
    k_IDirect3DRMMaterial2_QueryInterface,
    k_IDirect3DRMMaterial2_AddRef,
    k_IDirect3DRMMaterial2_Release,
    k_IDirect3DRMMaterial2_Clone,
    k_IDirect3DRMMaterial2_AddDestroyCallback,
    k_IDirect3DRMMaterial2_DeleteDestroyCallback,
    k_IDirect3DRMMaterial2_SetAppData,
    k_IDirect3DRMMaterial2_GetAppData,
    k_IDirect3DRMMaterial2_SetName,
    k_IDirect3DRMMaterial2_GetName,
    k_IDirect3DRMMaterial2_GetClassName,
    k_IDirect3DRMMaterial2_SetPower,
    k_IDirect3DRMMaterial2_SetSpecular,
    k_IDirect3DRMMaterial2_SetEmissive,
    k_IDirect3DRMMaterial2_GetPower,
    k_IDirect3DRMMaterial2_GetSpecular,
    k_IDirect3DRMMaterial2_GetEmissive,
    k_IDirect3DRMMaterial2_GetAmbient,
    k_IDirect3DRMMaterial2_SetAmbient,
};

/* The vtable of IDirect3DRMTexture of an interpolator. */
static const IDirect3DRMTextureVtbl k_IDirect3DRMTexture_vtbl = {
    k_IDirect3DRMTexture_QueryInterface,
    k_IDirect3DRMTexture_AddRef,
    k_IDirect3DRMTexture_Release,
    k_IDirect3DRMTexture_Clone,
    k_IDirect3DRMTexture_AddDestroyCallback,
    k_IDirect3DRMTexture_DeleteDestroyCallback,
    k_IDirect3DRMTexture_SetAppData,
    k_IDirect3DRMTexture_GetAppData,
    k_IDirect3DRMTexture_SetName,
    k_IDirect3DRMTexture_GetName,
    k_IDirect3DRMTexture_GetClassName,
    k_IDirect3DRMTexture_InitFromFile,
    k_IDirect3DRMTexture_InitFromSurface,
    k_IDirect3DRMTexture_InitFromResource,
    k_IDirect3DRMTexture_Changed,
    k_IDirect3DRMTexture_SetColors,
    k_IDirect3DRMTexture_SetShades,
    k_IDirect3DRMTexture_SetDecalSize,
    k_IDirect3DRMTexture_SetDecalOrigin,
    k_IDirect3DRMTexture_SetDecalScale,
    k_IDirect3DRMTexture_SetDecalTransparency,
    k_IDirect3DRMTexture_SetDecalTransparentColor,
    k_IDirect3DRMTexture_GetDecalSize,
    k_IDirect3DRMTexture_GetDecalOrigin,
    k_IDirect3DRMTexture_GetImage,
    k_IDirect3DRMTexture_GetShades,
    k_IDirect3DRMTexture_GetColors,
    k_IDirect3DRMTexture_GetDecalScale,
    k_IDirect3DRMTexture_GetDecalTransparency,
    k_IDirect3DRMTexture_GetDecalTransparentColor,
};

/* The vtable of IDirect3DRMTexture2 of an interpolator. */
static const IDirect3DRMTexture2Vtbl k_IDirect3DRMTexture2_vtbl = {
    k_IDirect3DRMTexture2_QueryInterface,
    k_IDirect3DRMTexture2_AddRef,
    k_IDirect3DRMTexture2_Release,
    k_IDirect3DRMTexture2_Clone,
    k_IDirect3DRMTexture2_AddDestroyCallback,
    k_IDirect3DRMTexture2_DeleteDestroyCallback,
    k_IDirect3DRMTexture2_SetAppData,
    k_IDirect3DRMTexture2_GetAppData,
    k_IDirect3DRMTexture2_SetName,
    k_IDirect3DRMTexture2_GetName,
    k_IDirect3DRMTexture2_GetClassName,
    k_IDirect3DRMTexture2_InitFromFile,
    k_IDirect3DRMTexture2_InitFromSurface,
    k_IDirect3DRMTexture2_InitFromResource,
    k_IDirect3DRMTexture2_Changed,
    k_IDirect3DRMTexture2_SetColors,
    k_IDirect3DRMTexture2_SetShades,
    k_IDirect3DRMTexture2_SetDecalSize,
    k_IDirect3DRMTexture2_SetDecalOrigin,
    k_IDirect3DRMTexture2_SetDecalScale,
    k_IDirect3DRMTexture2_SetDecalTransparency,
    k_IDirect3DRMTexture2_SetDecalTransparentColor,
    k_IDirect3DRMTexture2_GetDecalSize,
    k_IDirect3DRMTexture2_GetDecalOrigin,
    k_IDirect3DRMTexture2_GetImage,
    k_IDirect3DRMTexture2_GetShades,
    k_IDirect3DRMTexture2_GetColors,
    k_IDirect3DRMTexture2_GetDecalScale,
    k_IDirect3DRMTexture2_GetDecalTransparency,
    k_IDirect3DRMTexture2_GetDecalTransparentColor,
    k_IDirect3DRMTexture2_InitFromImage,
    k_IDirect3DRMTexture2_InitFromResource2,
    k_IDirect3DRMTexture2_GenerateMIPMap,
};

/* The vtable of IDirect3DRMTexture3 of an interpolator. */
static const IDirect3DRMTexture3Vtbl k_IDirect3DRMTexture3_vtbl = {
    k_IDirect3DRMTexture3_QueryInterface,
    k_IDirect3DRMTexture3_AddRef,
    k_IDirect3DRMTexture3_Release,
    k_IDirect3DRMTexture3_Clone,
    k_IDirect3DRMTexture3_AddDestroyCallback,
    k_IDirect3DRMTexture3_DeleteDestroyCallback,
    k_IDirect3DRMTexture3_SetAppData,
    k_IDirect3DRMTexture3_GetAppData,
    k_IDirect3DRMTexture3_SetName,
    k_IDirect3DRMTexture3_GetName,
    k_IDirect3DRMTexture3_GetClassName,
    k_IDirect3DRMTexture3_InitFromFile,
    k_IDirect3DRMTexture3_InitFromSurface,
    k_IDirect3DRMTexture3_InitFromResource,
    k_IDirect3DRMTexture3_Changed,
    k_IDirect3DRMTexture3_SetColors,
    k_IDirect3DRMTexture3_SetShades,
    k_IDirect3DRMTexture3_SetDecalSize,
    k_IDirect3DRMTexture3_SetDecalOrigin,
    k_IDirect3DRMTexture3_SetDecalScale,
    k_IDirect3DRMTexture3_SetDecalTransparency,
    k_IDirect3DRMTexture3_SetDecalTransparentColor,
    k_IDirect3DRMTexture3_GetDecalSize,
    k_IDirect3DRMTexture3_GetDecalOrigin,
    k_IDirect3DRMTexture3_GetImage,
    k_IDirect3DRMTexture3_GetShades,
    k_IDirect3DRMTexture3_GetColors,
    k_IDirect3DRMTexture3_GetDecalScale,
    k_IDirect3DRMTexture3_GetDecalTransparency,
    k_IDirect3DRMTexture3_GetDecalTransparentColor,
    k_IDirect3DRMTexture3_InitFromImage,
    k_IDirect3DRMTexture3_InitFromResource2,
    k_IDirect3DRMTexture3_GenerateMIPMap,
    k_IDirect3DRMTexture3_GetSurface,
    k_IDirect3DRMTexture3_SetCacheOptions,
    k_IDirect3DRMTexture3_GetCacheOptions,
    k_IDirect3DRMTexture3_SetDownsampleCallback,
    k_IDirect3DRMTexture3_SetValidationCallback,
};

/* All the vtables, their kinds, the places of their interfaces and
 * their IIDs. */
const rm_vtbl_entry rm_vtbls[] = {
    {&IDirect3DRM_vtbl, RM_KIND_D3DRM, offsetof(rm_d3drm, if1), &IID_IDirect3DRM},
    {&IDirect3DRM2_vtbl, RM_KIND_D3DRM, offsetof(rm_d3drm, if2), &IID_IDirect3DRM2},
    {&IDirect3DRM3_vtbl, RM_KIND_D3DRM, offsetof(rm_d3drm, if3), &IID_IDirect3DRM3},
    {&IDirect3DRMDevice_vtbl, RM_KIND_DEV, offsetof(rm_dev, if1), &IID_IDirect3DRMDevice},
    {&IDirect3DRMDevice2_vtbl, RM_KIND_DEV, offsetof(rm_dev, if2), &IID_IDirect3DRMDevice2},
    {&IDirect3DRMDevice3_vtbl, RM_KIND_DEV, offsetof(rm_dev, if3), &IID_IDirect3DRMDevice3},
    {&IDirect3DRMWinDevice_vtbl, RM_KIND_DEV, offsetof(rm_dev, ifw), &IID_IDirect3DRMWinDevice},
    {&IDirect3DRMViewport_vtbl, RM_KIND_VP, offsetof(rm_vp, if1), &IID_IDirect3DRMViewport},
    {&IDirect3DRMViewport2_vtbl, RM_KIND_VP, offsetof(rm_vp, if2), &IID_IDirect3DRMViewport2},
    {&IDirect3DRMFrame_vtbl, RM_KIND_FRAME, offsetof(rm_frame, if1), &IID_IDirect3DRMFrame},
    {&IDirect3DRMFrame2_vtbl, RM_KIND_FRAME, offsetof(rm_frame, if2), &IID_IDirect3DRMFrame2},
    {&IDirect3DRMFrame3_vtbl, RM_KIND_FRAME, offsetof(rm_frame, if3), &IID_IDirect3DRMFrame3},
    {&IDirect3DRMMesh_vtbl, RM_KIND_MESH, offsetof(rm_mesh, if1), &IID_IDirect3DRMMesh},
    {&IDirect3DRMMeshBuilder_vtbl, RM_KIND_MB, offsetof(rm_mb, if1), &IID_IDirect3DRMMeshBuilder},
    {&IDirect3DRMMeshBuilder2_vtbl, RM_KIND_MB, offsetof(rm_mb, if2), &IID_IDirect3DRMMeshBuilder2},
    {&IDirect3DRMMeshBuilder3_vtbl, RM_KIND_MB, offsetof(rm_mb, if3), &IID_IDirect3DRMMeshBuilder3},
    {&IDirect3DRMFace_vtbl, RM_KIND_FACE, offsetof(rm_face, if1), &IID_IDirect3DRMFace},
    {&IDirect3DRMFace2_vtbl, RM_KIND_FACE, offsetof(rm_face, if2), &IID_IDirect3DRMFace2},
    {&IDirect3DRMLight_vtbl, RM_KIND_LIGHT, offsetof(rm_light, if1), &IID_IDirect3DRMLight},
    {&IDirect3DRMTexture_vtbl, RM_KIND_TEX, offsetof(rm_tex, if1), &IID_IDirect3DRMTexture},
    {&IDirect3DRMTexture2_vtbl, RM_KIND_TEX, offsetof(rm_tex, if2), &IID_IDirect3DRMTexture2},
    {&IDirect3DRMTexture3_vtbl, RM_KIND_TEX, offsetof(rm_tex, if3), &IID_IDirect3DRMTexture3},
    {&IDirect3DRMWrap_vtbl, RM_KIND_WRAP, offsetof(rm_wrap, if1), &IID_IDirect3DRMWrap},
    {&IDirect3DRMMaterial_vtbl, RM_KIND_MAT, offsetof(rm_mat, if1), &IID_IDirect3DRMMaterial},
    {&IDirect3DRMMaterial2_vtbl, RM_KIND_MAT, offsetof(rm_mat, if2), &IID_IDirect3DRMMaterial2},
    {&IDirect3DRMAnimation_vtbl, RM_KIND_ANIM, offsetof(rm_anim, if1), &IID_IDirect3DRMAnimation},
    {&IDirect3DRMAnimation2_vtbl, RM_KIND_ANIM, offsetof(rm_anim, if2), &IID_IDirect3DRMAnimation2},
    {&IDirect3DRMAnimationSet_vtbl, RM_KIND_ASET, offsetof(rm_aset, if1), &IID_IDirect3DRMAnimationSet},
    {&IDirect3DRMAnimationSet2_vtbl, RM_KIND_ASET, offsetof(rm_aset, if2), &IID_IDirect3DRMAnimationSet2},
    {&IDirect3DRMUserVisual_vtbl, RM_KIND_UVIS, offsetof(rm_uvis, if1), &IID_IDirect3DRMUserVisual},
    {&IDirect3DRMShadow_vtbl, RM_KIND_SHADOW, offsetof(rm_shadow, if1), &IID_IDirect3DRMShadow},
    {&IDirect3DRMShadow2_vtbl, RM_KIND_SHADOW, offsetof(rm_shadow, if2), &IID_IDirect3DRMShadow2},
    {&IDirect3DRMClippedVisual_vtbl, RM_KIND_CLIP, offsetof(rm_clip, if1), &IID_IDirect3DRMClippedVisual},
    {&IDirect3DRMProgressiveMesh_vtbl, RM_KIND_PMESH, offsetof(rm_pmesh, if1), &IID_IDirect3DRMProgressiveMesh},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_VP, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_FRAME, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_MESH, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_LIGHT, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_MAT, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&IDirect3DRMInterpolator_vtbl, RM_KIND_IK_TEX, offsetof(rm_ik, ifi), &IID_IDirect3DRMInterpolator},
    {&k_IDirect3DRMViewport_vtbl, RM_KIND_IK_VP, offsetof(rm_ik, ik1), &IID_IDirect3DRMViewport},
    {&k_IDirect3DRMViewport2_vtbl, RM_KIND_IK_VP, offsetof(rm_ik, ik2), &IID_IDirect3DRMViewport2},
    {&k_IDirect3DRMFrame_vtbl, RM_KIND_IK_FRAME, offsetof(rm_ik, ik1), &IID_IDirect3DRMFrame},
    {&k_IDirect3DRMFrame2_vtbl, RM_KIND_IK_FRAME, offsetof(rm_ik, ik2), &IID_IDirect3DRMFrame2},
    {&k_IDirect3DRMFrame3_vtbl, RM_KIND_IK_FRAME, offsetof(rm_ik, ik3), &IID_IDirect3DRMFrame3},
    {&k_IDirect3DRMMesh_vtbl, RM_KIND_IK_MESH, offsetof(rm_ik, ik1), &IID_IDirect3DRMMesh},
    {&k_IDirect3DRMLight_vtbl, RM_KIND_IK_LIGHT, offsetof(rm_ik, ik1), &IID_IDirect3DRMLight},
    {&k_IDirect3DRMMaterial_vtbl, RM_KIND_IK_MAT, offsetof(rm_ik, ik1), &IID_IDirect3DRMMaterial},
    {&k_IDirect3DRMMaterial2_vtbl, RM_KIND_IK_MAT, offsetof(rm_ik, ik2), &IID_IDirect3DRMMaterial2},
    {&k_IDirect3DRMTexture_vtbl, RM_KIND_IK_TEX, offsetof(rm_ik, ik1), &IID_IDirect3DRMTexture},
    {&k_IDirect3DRMTexture2_vtbl, RM_KIND_IK_TEX, offsetof(rm_ik, ik2), &IID_IDirect3DRMTexture2},
    {&k_IDirect3DRMTexture3_vtbl, RM_KIND_IK_TEX, offsetof(rm_ik, ik3), &IID_IDirect3DRMTexture3},
    {NULL, 0, 0, NULL}};

/* Puts the vtables of the interfaces into an object of a kind. */
void rm_set_vtbls(rm_obj *o) {
  int i;
  for (i = 0; rm_vtbls[i].vtbl; i++)
    if (rm_vtbls[i].kind == o->kind)
      *(const void **)((char *)o + rm_vtbls[i].offset) = rm_vtbls[i].vtbl;
}
