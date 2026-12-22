/* dx6.c - the interfaces of DirectX 6 of softgfx: IDirect3D3,
 * IDirect3DDevice3, IDirect3DViewport3 and IDirect3DMaterial3.
 *
 * Each interface is a part of the object of the older interface. Most
 * methods call the methods of DirectX 5. The new methods of the device
 * use flexible vertex formats, vertex buffers and texture stages.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "d3d_int.h"

/* Gives the object of a version 3 interface pointer. */
#define OBJ3(p) ((d3d_object *)(void *)((char *)(p)-offsetof(d3d_object, iface3)))
#define DEV3(p) ((d3d_device *)(void *)((char *)(p)-offsetof(d3d_device, iface3)))
#define VP3(p) ((d3d_viewport *)(void *)((char *)(p)-offsetof(d3d_viewport, iface3)))
#define MAT3(p) ((d3d_material *)(void *)((char *)(p)-offsetof(d3d_material, iface3)))

/* ---- IDirect3D3 ---- */

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE obj3_QueryInterface(IDirect3D3 FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_obj2_vtbl.QueryInterface(&OBJ3(This)->iface, riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE obj3_AddRef(IDirect3D3 FAR *This) {
  return d3d_obj2_vtbl.AddRef(&OBJ3(This)->iface);
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE obj3_Release(IDirect3D3 FAR *This) {
  return d3d_obj2_vtbl.Release(&OBJ3(This)->iface);
}

/* Calls cb for each device. */
static HRESULT STDMETHODCALLTYPE obj3_EnumDevices(IDirect3D3 FAR *This,
                                                  LPD3DENUMDEVICESCALLBACK cb, LPVOID ctx) {
  return d3d_obj2_vtbl.EnumDevices(&OBJ3(This)->iface, cb, ctx);
}

/* Makes a light. */
static HRESULT STDMETHODCALLTYPE obj3_CreateLight(IDirect3D3 FAR *This, LPDIRECT3DLIGHT FAR *out,
                                                  IUnknown FAR *outer) {
  return d3d_obj2_vtbl.CreateLight(&OBJ3(This)->iface, out, outer);
}

/* Makes a material and gives its IDirect3DMaterial3 interface. */
static HRESULT STDMETHODCALLTYPE obj3_CreateMaterial(IDirect3D3 FAR *This,
                                                     LPDIRECT3DMATERIAL3 FAR *out,
                                                     IUnknown FAR *outer) {
  LPDIRECT3DMATERIAL2 m;
  HRESULT hr;
  (void)This;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  hr = d3d_material_create(&m);
  if (FAILED(hr))
    return hr;
  *out = &((d3d_material *)(void *)m)->iface3;
  return D3D_OK;
}

/* Makes a viewport and gives its IDirect3DViewport3 interface. */
static HRESULT STDMETHODCALLTYPE obj3_CreateViewport(IDirect3D3 FAR *This,
                                                     LPDIRECT3DVIEWPORT3 FAR *out,
                                                     IUnknown FAR *outer) {
  LPDIRECT3DVIEWPORT2 v;
  HRESULT hr;
  (void)This;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  hr = d3d_viewport_create(&v);
  if (FAILED(hr))
    return hr;
  *out = &((d3d_viewport *)(void *)v)->iface3;
  return D3D_OK;
}

/* Finds the device that agrees with a search. */
static HRESULT STDMETHODCALLTYPE obj3_FindDevice(IDirect3D3 FAR *This, LPD3DFINDDEVICESEARCH s,
                                                 LPD3DFINDDEVICERESULT r) {
  return d3d_obj2_vtbl.FindDevice(&OBJ3(This)->iface, s, r);
}

/* Makes a device that draws to a surface. The device uses the texture
 * stages of DirectX 6. */
static HRESULT STDMETHODCALLTYPE obj3_CreateDevice(IDirect3D3 FAR *This, REFCLSID guid,
                                                   LPDIRECTDRAWSURFACE4 surf,
                                                   LPDIRECT3DDEVICE3 FAR *out,
                                                   IUnknown FAR *outer) {
  dd_surface *s = DD_SURF(surf);
  LPDIRECT3DDEVICE2 d2;
  d3d_device *dev;
  HRESULT hr;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (!s)
    return DDERR_INVALIDPARAMS;
  hr = d3d_device_create(OBJ3(This), (const GUID *)guid, s, &d2);
  if (FAILED(hr))
    return hr;
  dev = (d3d_device *)(void *)d2;
  d3d_device_use_stages(dev);
  *out = &dev->iface3;
  return D3D_OK;
}

/* Makes a vertex buffer. */
static HRESULT STDMETHODCALLTYPE obj3_CreateVertexBuffer(IDirect3D3 FAR *This,
                                                         LPD3DVERTEXBUFFERDESC desc,
                                                         LPDIRECT3DVERTEXBUFFER FAR *out,
                                                         DWORD flags, IUnknown FAR *outer) {
  (void)This;
  (void)flags;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return d3d_vbuf_create(desc, 0, (void **)out);
}

/* Calls cb for each depth buffer format: 16-bit depth, 32-bit depth,
 * and 24-bit depth with an 8-bit stencil buffer. */
static HRESULT STDMETHODCALLTYPE obj3_EnumZBufferFormats(IDirect3D3 FAR *This, REFCLSID guid,
                                                         LPD3DENUMPIXELFORMATSCALLBACK cb,
                                                         LPVOID ctx) {
  static const DWORD fmts[3][4] = {
      /* bits, depth mask, stencil bits, stencil mask */
      {16, 0xFFFF, 0, 0},
      {32, 0xFFFFFFFFUL, 0, 0},
      {32, 0x00FFFFFFUL, 8, 0xFF000000UL},
  };
  DDPIXELFORMAT pf;
  int i;
  (void)This;
  if (!cb || !guid)
    return DDERR_INVALIDPARAMS;
  if (!d3d_is_device_guid((const GUID *)guid))
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < 3; i++) {
    memset(&pf, 0, sizeof(pf));
    pf.dwSize = sizeof(pf);
    pf.dwFlags = DDPF_ZBUFFER | (fmts[i][2] ? DDPF_STENCILBUFFER : 0);
    pf.dwZBufferBitDepth = fmts[i][0];
    pf.dwZBitMask = fmts[i][1];
    pf.dwStencilBitDepth = fmts[i][2];
    pf.dwStencilBitMask = fmts[i][3];
    if (cb(&pf, ctx) == D3DENUMRET_CANCEL)
      break;
  }
  return D3D_OK;
}

/* softgfx keeps all the textures in system memory: there is nothing
 * to remove. */
static HRESULT STDMETHODCALLTYPE obj3_EvictManagedTextures(IDirect3D3 FAR *This) {
  (void)This;
  return D3D_OK;
}

const IDirect3D3Vtbl d3d_obj3_vtbl = {
    obj3_QueryInterface,     obj3_AddRef,         obj3_Release,
    obj3_EnumDevices,        obj3_CreateLight,    obj3_CreateMaterial,
    obj3_CreateViewport,     obj3_FindDevice,     obj3_CreateDevice,
    obj3_CreateVertexBuffer, obj3_EnumZBufferFormats, obj3_EvictManagedTextures};

/* ---- IDirect3DDevice3 ---- */

/* Gives the IDirect3DDevice2 pointer of an IDirect3DDevice3 pointer. */
#define D2(p) (&DEV3(p)->iface)

/* Gives the device of an IDirect3DDevice3 pointer of softgfx, or
 * NULL. */
d3d_device *d3d_device_from3(const void FAR *p) {
  const IDirect3DDevice3 FAR *i = (const IDirect3DDevice3 FAR *)p;
  if (!i || i->lpVtbl != (const void *)&d3d_dev3_vtbl)
    return NULL;
  return DEV3(i);
}

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE dev3_QueryInterface(IDirect3DDevice3 FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_dev2_vtbl.QueryInterface(D2(This), riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE dev3_AddRef(IDirect3DDevice3 FAR *This) {
  return d3d_dev2_vtbl.AddRef(D2(This));
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE dev3_Release(IDirect3DDevice3 FAR *This) {
  return d3d_dev2_vtbl.Release(D2(This));
}

/* Gives the HAL and the software descriptions of the device. */
static HRESULT STDMETHODCALLTYPE dev3_GetCaps(IDirect3DDevice3 FAR *This, LPD3DDEVICEDESC hw,
                                              LPD3DDEVICEDESC hel) {
  return d3d_dev2_vtbl.GetCaps(D2(This), hw, hel);
}

/* Gives the statistics of the device. */
static HRESULT STDMETHODCALLTYPE dev3_GetStats(IDirect3DDevice3 FAR *This, LPD3DSTATS s) {
  return d3d_dev2_vtbl.GetStats(D2(This), s);
}

/* Adds a viewport to the device. */
static HRESULT STDMETHODCALLTYPE dev3_AddViewport(IDirect3DDevice3 FAR *This,
                                                  LPDIRECT3DVIEWPORT3 v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  return d3d_dev2_vtbl.AddViewport(D2(This), &vp->iface);
}

/* Removes a viewport from the device. */
static HRESULT STDMETHODCALLTYPE dev3_DeleteViewport(IDirect3DDevice3 FAR *This,
                                                     LPDIRECT3DVIEWPORT3 v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  return d3d_dev2_vtbl.DeleteViewport(D2(This), &vp->iface);
}

/* Gives a viewport of the list of the device, as IDirect3DViewport3. */
static HRESULT STDMETHODCALLTYPE dev3_NextViewport(IDirect3DDevice3 FAR *This,
                                                   LPDIRECT3DVIEWPORT3 ref,
                                                   LPDIRECT3DVIEWPORT3 FAR *out, DWORD flags) {
  d3d_viewport *r = d3d_viewport_from(ref);
  LPDIRECT3DVIEWPORT2 v2 = NULL;
  HRESULT hr;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  hr = d3d_dev2_vtbl.NextViewport(D2(This), r ? &r->iface : NULL, &v2, flags);
  if (SUCCEEDED(hr) && v2)
    *out = &d3d_viewport_from(v2)->iface3;
  return hr;
}

/* The callback and the context of EnumTextureFormats of DirectX 6. */
typedef struct pf_enum {
  LPD3DENUMPIXELFORMATSCALLBACK cb;
  LPVOID ctx;
} pf_enum;

/* Gives the pixel format of a texture format to the callback of
 * DirectX 6. */
static HRESULT FAR PASCAL pf_adapter(LPDDSURFACEDESC d, LPVOID ctx) {
  pf_enum *e = (pf_enum *)ctx;
  return e->cb(&d->ddpfPixelFormat, e->ctx);
}

/* Calls cb for the pixel format of each texture format. */
static HRESULT STDMETHODCALLTYPE dev3_EnumTextureFormats(IDirect3DDevice3 FAR *This,
                                                        LPD3DENUMPIXELFORMATSCALLBACK cb,
                                                        LPVOID ctx) {
  pf_enum e;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  e.cb = cb;
  e.ctx = ctx;
  return d3d_dev2_vtbl.EnumTextureFormats(D2(This), pf_adapter, &e);
}

/* Starts a scene. */
static HRESULT STDMETHODCALLTYPE dev3_BeginScene(IDirect3DDevice3 FAR *This) {
  return d3d_dev2_vtbl.BeginScene(D2(This));
}

/* Ends a scene. */
static HRESULT STDMETHODCALLTYPE dev3_EndScene(IDirect3DDevice3 FAR *This) {
  return d3d_dev2_vtbl.EndScene(D2(This));
}

/* Gives the IDirect3D3 interface of the Direct3D object. */
static HRESULT STDMETHODCALLTYPE dev3_GetDirect3D(IDirect3DDevice3 FAR *This,
                                                  LPDIRECT3D3 FAR *out) {
  d3d_device *dev = DEV3(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  d3d_obj2_vtbl.AddRef(&dev->d3d->iface);
  *out = &dev->d3d->iface3;
  return D3D_OK;
}

/* Sets the current viewport. */
static HRESULT STDMETHODCALLTYPE dev3_SetCurrentViewport(IDirect3DDevice3 FAR *This,
                                                         LPDIRECT3DVIEWPORT3 v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  return d3d_dev2_vtbl.SetCurrentViewport(D2(This), &vp->iface);
}

/* Gives the current viewport, as IDirect3DViewport3. */
static HRESULT STDMETHODCALLTYPE dev3_GetCurrentViewport(IDirect3DDevice3 FAR *This,
                                                         LPDIRECT3DVIEWPORT3 FAR *out) {
  d3d_device *dev = DEV3(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!dev->cur)
    return D3DERR_NOCURRENTVIEWPORT;
  d3d_vp2_vtbl.AddRef(&dev->cur->iface);
  *out = &dev->cur->iface3;
  return D3D_OK;
}

/* Changes the render target. */
static HRESULT STDMETHODCALLTYPE dev3_SetRenderTarget(IDirect3DDevice3 FAR *This,
                                                      LPDIRECTDRAWSURFACE4 surf, DWORD flags) {
  dd_surface *s = DD_SURF(surf);
  if (!s)
    return DDERR_INVALIDPARAMS;
  return d3d_dev2_vtbl.SetRenderTarget(D2(This), &s->iface1, flags);
}

/* Gives the render target as IDirectDrawSurface4, with one more
 * reference. */
static HRESULT STDMETHODCALLTYPE dev3_GetRenderTarget(IDirect3DDevice3 FAR *This,
                                                      LPDIRECTDRAWSURFACE4 FAR *out) {
  d3d_device *dev = DEV3(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!dev->rt)
    return DDERR_GENERIC;
  dev->rt->iface4.lpVtbl->AddRef(&dev->rt->iface4);
  *out = &dev->rt->iface4;
  return D3D_OK;
}

/* Starts a primitive of vertices of the format fvf that Vertex
 * gives. */
static HRESULT STDMETHODCALLTYPE dev3_Begin(IDirect3DDevice3 FAR *This, D3DPRIMITIVETYPE pt,
                                            DWORD fvf, DWORD flags) {
  return d3d_device_begin(DEV3(This), pt, fvf, NULL, 0, flags);
}

/* Starts a primitive of the vertices verts and of indices that Index
 * gives. */
static HRESULT STDMETHODCALLTYPE dev3_BeginIndexed(IDirect3DDevice3 FAR *This,
                                                   D3DPRIMITIVETYPE pt, DWORD fvf, LPVOID verts,
                                                   DWORD n, DWORD flags) {
  if (!verts)
    return DDERR_INVALIDPARAMS;
  return d3d_device_begin(DEV3(This), pt, fvf, verts, n, flags);
}

/* Adds a vertex to the primitive of Begin. */
static HRESULT STDMETHODCALLTYPE dev3_Vertex(IDirect3DDevice3 FAR *This, LPVOID v) {
  return d3d_device_vertex(DEV3(This), v);
}

/* Adds an index to the primitive of BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev3_Index(IDirect3DDevice3 FAR *This, WORD i) {
  return d3d_device_index(DEV3(This), i);
}

/* Draws the primitive of Begin or BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev3_End(IDirect3DDevice3 FAR *This, DWORD flags) {
  (void)flags;
  return d3d_device_end(DEV3(This));
}

/* Gives a render state. */
static HRESULT STDMETHODCALLTYPE dev3_GetRenderState(IDirect3DDevice3 FAR *This,
                                                     D3DRENDERSTATETYPE t, LPDWORD v) {
  return d3d_dev2_vtbl.GetRenderState(D2(This), t, v);
}

/* Changes a render state. */
static HRESULT STDMETHODCALLTYPE dev3_SetRenderState(IDirect3DDevice3 FAR *This,
                                                     D3DRENDERSTATETYPE t, DWORD v) {
  return d3d_dev2_vtbl.SetRenderState(D2(This), t, v);
}

/* Gives a light state. */
static HRESULT STDMETHODCALLTYPE dev3_GetLightState(IDirect3DDevice3 FAR *This,
                                                    D3DLIGHTSTATETYPE t, LPDWORD v) {
  return d3d_dev2_vtbl.GetLightState(D2(This), t, v);
}

/* Changes a light state. */
static HRESULT STDMETHODCALLTYPE dev3_SetLightState(IDirect3DDevice3 FAR *This,
                                                    D3DLIGHTSTATETYPE t, DWORD v) {
  return d3d_dev2_vtbl.SetLightState(D2(This), t, v);
}

/* Changes a transform. */
static HRESULT STDMETHODCALLTYPE dev3_SetTransform(IDirect3DDevice3 FAR *This,
                                                   D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  return d3d_dev2_vtbl.SetTransform(D2(This), t, m);
}

/* Gives a transform. */
static HRESULT STDMETHODCALLTYPE dev3_GetTransform(IDirect3DDevice3 FAR *This,
                                                   D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  return d3d_dev2_vtbl.GetTransform(D2(This), t, m);
}

/* Multiplies a transform. */
static HRESULT STDMETHODCALLTYPE dev3_MultiplyTransform(IDirect3DDevice3 FAR *This,
                                                        D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  return d3d_dev2_vtbl.MultiplyTransform(D2(This), t, m);
}

/* Draws a primitive of n vertices of the format fvf. */
static HRESULT STDMETHODCALLTYPE dev3_DrawPrimitive(IDirect3DDevice3 FAR *This,
                                                    D3DPRIMITIVETYPE pt, DWORD fvf, LPVOID v,
                                                    DWORD n, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  hr = d3d_vsrc_fvf(&src, fvf, v, n);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of nv vertices of the format fvf. */
static HRESULT STDMETHODCALLTYPE dev3_DrawIndexedPrimitive(IDirect3DDevice3 FAR *This,
                                                           D3DPRIMITIVETYPE pt, DWORD fvf,
                                                           LPVOID v, DWORD nv, LPWORD idx,
                                                           DWORD ni, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = d3d_vsrc_fvf(&src, fvf, v, nv);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, idx, ni, flags);
}

/* Keeps the clip status. */
static HRESULT STDMETHODCALLTYPE dev3_SetClipStatus(IDirect3DDevice3 FAR *This,
                                                    LPD3DCLIPSTATUS c) {
  return d3d_dev2_vtbl.SetClipStatus(D2(This), c);
}

/* Gives the clip status. */
static HRESULT STDMETHODCALLTYPE dev3_GetClipStatus(IDirect3DDevice3 FAR *This,
                                                    LPD3DCLIPSTATUS c) {
  return d3d_dev2_vtbl.GetClipStatus(D2(This), c);
}

/* Draws a primitive of n vertices whose values are in separate
 * arrays. */
static HRESULT STDMETHODCALLTYPE dev3_DrawPrimitiveStrided(IDirect3DDevice3 FAR *This,
                                                           D3DPRIMITIVETYPE pt, DWORD fvf,
                                                           LPD3DDRAWPRIMITIVESTRIDEDDATA d,
                                                           DWORD n, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  hr = d3d_vsrc_strided(&src, fvf, d, n);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of nv vertices whose values are in
 * separate arrays. */
static HRESULT STDMETHODCALLTYPE dev3_DrawIndexedPrimitiveStrided(
    IDirect3DDevice3 FAR *This, D3DPRIMITIVETYPE pt, DWORD fvf, LPD3DDRAWPRIMITIVESTRIDEDDATA d,
    DWORD nv, LPWORD idx, DWORD ni, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = d3d_vsrc_strided(&src, fvf, d, nv);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, idx, ni, flags);
}

/* Fills src for the vertices of the buffer vb. Gives an error when the
 * buffer cannot be drawn. */
static HRESULT vb_source(d3d_vbuf *vb, d3d_vsrc *src) {
  if (!vb)
    return DDERR_INVALIDPARAMS;
  if (vb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  return d3d_vsrc_fvf(src, vb->fvf, vb->data, vb->count);
}

/* Draws n vertices of a vertex buffer, from the vertex start. */
static HRESULT STDMETHODCALLTYPE dev3_DrawPrimitiveVB(IDirect3DDevice3 FAR *This,
                                                      D3DPRIMITIVETYPE pt,
                                                      LPDIRECT3DVERTEXBUFFER b, DWORD start,
                                                      DWORD n, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vbuf *vb = d3d_vbuf_from(b);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  hr = vb_source(vb, &src);
  if (FAILED(hr))
    return hr;
  if (start > vb->count || n > vb->count - start)
    return DDERR_INVALIDPARAMS;
  hr = d3d_vsrc_fvf(&src, vb->fvf, vb->data + (size_t)start * vb->stride, n);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, NULL, 0, flags);
}

/* Draws an indexed primitive of the vertices of a vertex buffer. */
static HRESULT STDMETHODCALLTYPE dev3_DrawIndexedPrimitiveVB(IDirect3DDevice3 FAR *This,
                                                             D3DPRIMITIVETYPE pt,
                                                             LPDIRECT3DVERTEXBUFFER b,
                                                             LPWORD idx, DWORD ni, DWORD flags) {
  d3d_device *dev = DEV3(This);
  d3d_vsrc src;
  HRESULT hr;
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  hr = vb_source(d3d_vbuf_from(b), &src);
  if (FAILED(hr))
    return hr;
  return d3d_device_draw_src(dev, pt, &src, idx, ni, flags);
}

/* Gives the clip status bits of n spheres (centers c, radii r) for the
 * view volume of the current transforms. Each result has the union bit
 * of each plane that cuts the sphere, and also the intersection bit of
 * each plane when the full sphere is outside that plane. */
static HRESULT STDMETHODCALLTYPE dev3_ComputeSphereVisibility(IDirect3DDevice3 FAR *This,
                                                              LPD3DVECTOR c, LPD3DVALUE r,
                                                              DWORD n, DWORD flags,
                                                              LPDWORD out) {
  d3d_device *dev = DEV3(This);
  static const DWORD bits[6] = {D3DCLIP_LEFT,   D3DCLIP_RIGHT, D3DCLIP_BOTTOM,
                                D3DCLIP_TOP,    D3DCLIP_FRONT, D3DCLIP_BACK};
  D3DMATRIX m;
  float pl[6][4];
  const float *a;
  DWORD i;
  int k, j;
  (void)flags;
  if (!c || !r || !out)
    return DDERR_INVALIDPARAMS;
  d3d_mat_mul(&m, &dev->world, &dev->view);
  d3d_mat_mul(&m, &m, &dev->proj);
  a = &m._11;
  /* The planes in model space. Column j of m gives the clip value j: a
   * point is in the volume when -w <= x <= w, -w <= y <= w and
   * 0 <= z <= w. */
  for (k = 0; k < 4; k++) {
    float x = a[k * 4], y = a[k * 4 + 1], z = a[k * 4 + 2], w = a[k * 4 + 3];
    pl[0][k] = w + x; /* left: x >= -w */
    pl[1][k] = w - x; /* right: x <= w */
    pl[2][k] = w + y; /* bottom: y >= -w */
    pl[3][k] = w - y; /* top: y <= w */
    pl[4][k] = z;     /* front: z >= 0 */
    pl[5][k] = w - z; /* back: z <= w */
  }
  for (k = 0; k < 6; k++) {
    float l = (float)sqrt(pl[k][0] * pl[k][0] + pl[k][1] * pl[k][1] + pl[k][2] * pl[k][2]);
    if (l > 0.0f)
      for (j = 0; j < 4; j++)
        pl[k][j] /= l;
  }
  for (i = 0; i < n; i++) {
    DWORD res = 0;
    for (k = 0; k < 6; k++) {
      float d = pl[k][0] * c[i].x + pl[k][1] * c[i].y + pl[k][2] * c[i].z + pl[k][3];
      if (d < -r[i])
        res |= bits[k] | (bits[k] << 12);
      else if (d < r[i])
        res |= bits[k];
    }
    out[i] = res;
  }
  return D3D_OK;
}

/* Gives the texture of a stage, with one more reference. */
static HRESULT STDMETHODCALLTYPE dev3_GetTexture(IDirect3DDevice3 FAR *This, DWORD stage,
                                                 LPDIRECT3DTEXTURE2 FAR *out) {
  d3d_device *dev = DEV3(This);
  d3d_texture *t;
  if (!out || stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  t = dev->stage_tex[stage];
  *out = NULL;
  if (t) {
    t->iface.lpVtbl->AddRef(&t->iface);
    *out = &t->iface;
  }
  return D3D_OK;
}

/* Sets the texture of a stage. NULL removes the texture. */
static HRESULT STDMETHODCALLTYPE dev3_SetTexture(IDirect3DDevice3 FAR *This, DWORD stage,
                                                 LPDIRECT3DTEXTURE2 tex) {
  d3d_device *dev = DEV3(This);
  d3d_texture *t = d3d_texture_from(tex);
  if (tex && !t)
    return DDERR_INVALIDPARAMS;
  if (stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  d3d_device_use_stages(dev);
  return d3d_device_set_texture(dev, stage, t);
}

/* Gives a state of a texture stage. */
static HRESULT STDMETHODCALLTYPE dev3_GetTextureStageState(IDirect3DDevice3 FAR *This, DWORD stage,
                                                           D3DTEXTURESTAGESTATETYPE t,
                                                           LPDWORD v) {
  d3d_device *dev = DEV3(This);
  if (!v || stage >= D3D_NUM_STAGES || t < 1 || t >= D3D_NUM_TSS7)
    return DDERR_INVALIDPARAMS;
  *v = dev->tss[stage][t];
  return D3D_OK;
}

/* Changes a state of a texture stage. */
static HRESULT STDMETHODCALLTYPE dev3_SetTextureStageState(IDirect3DDevice3 FAR *This, DWORD stage,
                                                           D3DTEXTURESTAGESTATETYPE t, DWORD v) {
  d3d_device *dev = DEV3(This);
  if (t >= D3D_NUM_TSS7)
    return DDERR_INVALIDPARAMS;
  d3d_device_use_stages(dev);
  return d3d_device_set_tss(dev, stage, (DWORD)t, v);
}

/* Tells if softgfx can draw with the texture stages in one pass. */
static HRESULT STDMETHODCALLTYPE dev3_ValidateDevice(IDirect3DDevice3 FAR *This, LPDWORD passes) {
  HRESULT hr = d3d_device_validate(DEV3(This));
  if (passes)
    *passes = SUCCEEDED(hr) ? 1 : 0;
  return hr;
}

const IDirect3DDevice3Vtbl d3d_dev3_vtbl = {
    dev3_QueryInterface,         dev3_AddRef,
    dev3_Release,                dev3_GetCaps,
    dev3_GetStats,               dev3_AddViewport,
    dev3_DeleteViewport,         dev3_NextViewport,
    dev3_EnumTextureFormats,     dev3_BeginScene,
    dev3_EndScene,               dev3_GetDirect3D,
    dev3_SetCurrentViewport,     dev3_GetCurrentViewport,
    dev3_SetRenderTarget,        dev3_GetRenderTarget,
    dev3_Begin,                  dev3_BeginIndexed,
    dev3_Vertex,                 dev3_Index,
    dev3_End,                    dev3_GetRenderState,
    dev3_SetRenderState,         dev3_GetLightState,
    dev3_SetLightState,          dev3_SetTransform,
    dev3_GetTransform,           dev3_MultiplyTransform,
    dev3_DrawPrimitive,          dev3_DrawIndexedPrimitive,
    dev3_SetClipStatus,          dev3_GetClipStatus,
    dev3_DrawPrimitiveStrided,   dev3_DrawIndexedPrimitiveStrided,
    dev3_DrawPrimitiveVB,        dev3_DrawIndexedPrimitiveVB,
    dev3_ComputeSphereVisibility, dev3_GetTexture,
    dev3_SetTexture,             dev3_GetTextureStageState,
    dev3_SetTextureStageState,   dev3_ValidateDevice};

/* ---- IDirect3DViewport3 ---- */

/* Gives the IDirect3DViewport2 pointer of an IDirect3DViewport3
 * pointer. */
#define VP2(p) (&VP3(p)->iface)

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE vp3_QueryInterface(IDirect3DViewport3 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  return d3d_vp2_vtbl.QueryInterface(VP2(This), riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE vp3_AddRef(IDirect3DViewport3 FAR *This) {
  return d3d_vp2_vtbl.AddRef(VP2(This));
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE vp3_Release(IDirect3DViewport3 FAR *This) {
  return d3d_vp2_vtbl.Release(VP2(This));
}

/* The viewport is ready when it is made. */
static HRESULT STDMETHODCALLTYPE vp3_Initialize(IDirect3DViewport3 FAR *This, LPDIRECT3D d3d) {
  return d3d_vp2_vtbl.Initialize(VP2(This), d3d);
}

/* Gives the viewport as a D3DVIEWPORT. */
static HRESULT STDMETHODCALLTYPE vp3_GetViewport(IDirect3DViewport3 FAR *This, LPD3DVIEWPORT d) {
  return d3d_vp2_vtbl.GetViewport(VP2(This), d);
}

/* Sets the viewport from a D3DVIEWPORT. */
static HRESULT STDMETHODCALLTYPE vp3_SetViewport(IDirect3DViewport3 FAR *This, LPD3DVIEWPORT d) {
  return d3d_vp2_vtbl.SetViewport(VP2(This), d);
}

/* Transforms vertices with the transforms of the device. */
static HRESULT STDMETHODCALLTYPE vp3_TransformVertices(IDirect3DViewport3 FAR *This, DWORD count,
                                                       LPD3DTRANSFORMDATA d, DWORD flags,
                                                       LPDWORD offscreen) {
  return d3d_vp2_vtbl.TransformVertices(VP2(This), count, d, flags, offscreen);
}

/* Lights elements (not supported, as in DirectX 5). */
static HRESULT STDMETHODCALLTYPE vp3_LightElements(IDirect3DViewport3 FAR *This, DWORD count,
                                                   LPD3DLIGHTDATA d) {
  return d3d_vp2_vtbl.LightElements(VP2(This), count, d);
}

/* Sets the background material. */
static HRESULT STDMETHODCALLTYPE vp3_SetBackground(IDirect3DViewport3 FAR *This,
                                                   D3DMATERIALHANDLE h) {
  return d3d_vp2_vtbl.SetBackground(VP2(This), h);
}

/* Gives the background material. */
static HRESULT STDMETHODCALLTYPE vp3_GetBackground(IDirect3DViewport3 FAR *This,
                                                   LPD3DMATERIALHANDLE h, LPBOOL valid) {
  return d3d_vp2_vtbl.GetBackground(VP2(This), h, valid);
}

/* Sets a background depth surface (not supported). */
static HRESULT STDMETHODCALLTYPE vp3_SetBackgroundDepth(IDirect3DViewport3 FAR *This,
                                                        LPDIRECTDRAWSURFACE s) {
  return d3d_vp2_vtbl.SetBackgroundDepth(VP2(This), s);
}

/* Gives no background depth surface. */
static HRESULT STDMETHODCALLTYPE vp3_GetBackgroundDepth(IDirect3DViewport3 FAR *This,
                                                        LPDIRECTDRAWSURFACE FAR *s, LPBOOL valid) {
  return d3d_vp2_vtbl.GetBackgroundDepth(VP2(This), s, valid);
}

/* Clears rectangles with the background material. */
static HRESULT STDMETHODCALLTYPE vp3_Clear(IDirect3DViewport3 FAR *This, DWORD count,
                                           LPD3DRECT r, DWORD flags) {
  return d3d_vp2_vtbl.Clear(VP2(This), count, r, flags);
}

/* Adds a light to the viewport. */
static HRESULT STDMETHODCALLTYPE vp3_AddLight(IDirect3DViewport3 FAR *This, LPDIRECT3DLIGHT l) {
  return d3d_vp2_vtbl.AddLight(VP2(This), l);
}

/* Removes a light from the viewport. */
static HRESULT STDMETHODCALLTYPE vp3_DeleteLight(IDirect3DViewport3 FAR *This,
                                                 LPDIRECT3DLIGHT l) {
  return d3d_vp2_vtbl.DeleteLight(VP2(This), l);
}

/* Gives a light of the list of the viewport. */
static HRESULT STDMETHODCALLTYPE vp3_NextLight(IDirect3DViewport3 FAR *This, LPDIRECT3DLIGHT ref,
                                               LPDIRECT3DLIGHT FAR *out, DWORD flags) {
  return d3d_vp2_vtbl.NextLight(VP2(This), ref, out, flags);
}

/* Gives the viewport. */
static HRESULT STDMETHODCALLTYPE vp3_GetViewport2(IDirect3DViewport3 FAR *This,
                                                  LPD3DVIEWPORT2 d) {
  return d3d_vp2_vtbl.GetViewport2(VP2(This), d);
}

/* Sets the viewport. */
static HRESULT STDMETHODCALLTYPE vp3_SetViewport2(IDirect3DViewport3 FAR *This,
                                                  LPD3DVIEWPORT2 d) {
  return d3d_vp2_vtbl.SetViewport2(VP2(This), d);
}

/* Sets a background depth surface (not supported). */
static HRESULT STDMETHODCALLTYPE vp3_SetBackgroundDepth2(IDirect3DViewport3 FAR *This,
                                                         LPDIRECTDRAWSURFACE4 s) {
  (void)This;
  (void)s;
  return DDERR_UNSUPPORTED;
}

/* Gives no background depth surface. */
static HRESULT STDMETHODCALLTYPE vp3_GetBackgroundDepth2(IDirect3DViewport3 FAR *This,
                                                         LPDIRECTDRAWSURFACE4 FAR *s,
                                                         LPBOOL valid) {
  (void)This;
  if (!s || !valid)
    return DDERR_INVALIDPARAMS;
  *s = NULL;
  *valid = FALSE;
  return D3D_OK;
}

/* Clears rectangles of the render target, the depth buffer and the
 * stencil buffer with the given values. */
static HRESULT STDMETHODCALLTYPE vp3_Clear2(IDirect3DViewport3 FAR *This, DWORD count,
                                            LPD3DRECT r, DWORD flags, D3DCOLOR color,
                                            D3DVALUE z, DWORD stencil) {
  d3d_viewport *vp = VP3(This);
  if (!vp->dev)
    return D3DERR_VIEWPORTHASNODEVICE;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  return d3d_device_clear2(vp->dev, &vp->vp, count, r, flags, color, z, stencil);
}

const IDirect3DViewport3Vtbl d3d_vp3_vtbl = {
    vp3_QueryInterface,     vp3_AddRef,           vp3_Release,
    vp3_Initialize,         vp3_GetViewport,      vp3_SetViewport,
    vp3_TransformVertices,  vp3_LightElements,    vp3_SetBackground,
    vp3_GetBackground,      vp3_SetBackgroundDepth, vp3_GetBackgroundDepth,
    vp3_Clear,              vp3_AddLight,         vp3_DeleteLight,
    vp3_NextLight,          vp3_GetViewport2,     vp3_SetViewport2,
    vp3_SetBackgroundDepth2, vp3_GetBackgroundDepth2, vp3_Clear2};

/* ---- IDirect3DMaterial3 ---- */

/* Gives the IDirect3DMaterial2 pointer of an IDirect3DMaterial3
 * pointer. */
#define M2(p) (&MAT3(p)->iface)

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE mat3_QueryInterface(IDirect3DMaterial3 FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return d3d_mat2_vtbl.QueryInterface(M2(This), riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE mat3_AddRef(IDirect3DMaterial3 FAR *This) {
  return d3d_mat2_vtbl.AddRef(M2(This));
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE mat3_Release(IDirect3DMaterial3 FAR *This) {
  return d3d_mat2_vtbl.Release(M2(This));
}

/* Changes the material. */
static HRESULT STDMETHODCALLTYPE mat3_SetMaterial(IDirect3DMaterial3 FAR *This, LPD3DMATERIAL d) {
  return d3d_mat2_vtbl.SetMaterial(M2(This), d);
}

/* Gives the material. */
static HRESULT STDMETHODCALLTYPE mat3_GetMaterial(IDirect3DMaterial3 FAR *This, LPD3DMATERIAL d) {
  return d3d_mat2_vtbl.GetMaterial(M2(This), d);
}

/* Gives the handle of the material. All the devices use the same
 * handle. */
static HRESULT STDMETHODCALLTYPE mat3_GetHandle(IDirect3DMaterial3 FAR *This,
                                                LPDIRECT3DDEVICE3 d, LPD3DMATERIALHANDLE h) {
  d3d_device *dev = d3d_device_from3(d);
  return d3d_mat2_vtbl.GetHandle(M2(This), dev ? &dev->iface : NULL, h);
}

const IDirect3DMaterial3Vtbl d3d_mat3_vtbl = {mat3_QueryInterface, mat3_AddRef,
                                              mat3_Release,        mat3_SetMaterial,
                                              mat3_GetMaterial,    mat3_GetHandle};
