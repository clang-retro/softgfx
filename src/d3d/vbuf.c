/* vbuf.c - the IDirect3DVertexBuffer interface of softgfx (DirectX 6)
 * and IDirect3DVertexBuffer7 (DirectX 7).
 *
 * A vertex buffer keeps vertices of one flexible vertex format in
 * system memory. A device draws them with DrawPrimitiveVB and
 * DrawIndexedPrimitiveVB. ProcessVertices transforms and lights the
 * vertices of one buffer into a buffer of screen vertices.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The largest number of vertices in a buffer. */
#define VB_MAX_VERTICES 0x100000UL

/* Gives the object of an IDirect3DVertexBuffer pointer. */
#define VB(p) ((d3d_vbuf *)(void *)(p))
/* Gives the object of an IDirect3DVertexBuffer7 pointer. */
#define VB7(p) ((d3d_vbuf *)(void *)((char *)(p)-offsetof(d3d_vbuf, iface7)))

/* Gives IUnknown and IDirect3DVertexBuffer. */
static HRESULT STDMETHODCALLTYPE vb_QueryInterface(IDirect3DVertexBuffer FAR *This, REFIID riid,
                                                   LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DVertexBuffer)) {
    VB(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DVertexBuffer7)) {
    VB(This)->ref++;
    *ppv = &VB(This)->iface7;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE vb_AddRef(IDirect3DVertexBuffer FAR *This) {
  return ++VB(This)->ref;
}

/* Removes a reference. After the last one, frees the buffer. */
static ULONG STDMETHODCALLTYPE vb_Release(IDirect3DVertexBuffer FAR *This) {
  d3d_vbuf *vb = VB(This);
  ULONG r = --vb->ref;
  if (r)
    return r;
  free(vb->data);
  free(vb);
  return 0;
}

/* Gives the address and the size of the vertices. The vertices stay at
 * the same address until the buffer is released. */
static HRESULT STDMETHODCALLTYPE vb_Lock(IDirect3DVertexBuffer FAR *This, DWORD flags,
                                         LPVOID FAR *ptr, LPDWORD size) {
  d3d_vbuf *vb = VB(This);
  (void)flags;
  if (!ptr)
    return DDERR_INVALIDPARAMS;
  *ptr = NULL;
  if (vb->optimized)
    return D3DERR_VERTEXBUFFEROPTIMIZED;
  vb->locked++;
  *ptr = vb->data;
  if (size)
    *size = vb->stride * vb->count;
  return D3D_OK;
}

/* Removes one lock. */
static HRESULT STDMETHODCALLTYPE vb_Unlock(IDirect3DVertexBuffer FAR *This) {
  d3d_vbuf *vb = VB(This);
  if (!vb->locked)
    return D3DERR_VERTEXBUFFERUNLOCKFAILED;
  vb->locked--;
  return D3D_OK;
}

/* Transforms (and lights) count vertices of the buffer src, from the
 * vertex si, into this buffer, from the vertex di. This buffer must
 * have screen vertices (D3DFVF_XYZRHW). */
static HRESULT STDMETHODCALLTYPE vb_ProcessVertices(IDirect3DVertexBuffer FAR *This, DWORD op,
                                                    DWORD di, DWORD count,
                                                    LPDIRECT3DVERTEXBUFFER src, DWORD si,
                                                    LPDIRECT3DDEVICE3 d, DWORD flags) {
  d3d_vbuf *vb = VB(This), *sb = d3d_vbuf_from(src);
  d3d_device *dev = d3d_device_from3(d);
  d3d_vsrc s;
  if (!sb || !dev)
    return DDERR_INVALIDPARAMS;
  if (di > vb->count || count > vb->count - di || si > sb->count || count > sb->count - si)
    return DDERR_INVALIDPARAMS;
  if (vb->locked || sb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  if (vb->optimized)
    return D3DERR_VERTEXBUFFEROPTIMIZED;
  d3d_vsrc_fvf(&s, sb->fvf, sb->data, sb->count);
  return d3d_process_vertices(dev, &s, si, count, op, vb->data, vb->fvf, di, flags);
}

/* Transforms (and lights) count vertices of src, from the vertex si,
 * into the buffer vb, from the vertex di. */
static HRESULT process(d3d_vbuf *vb, DWORD op, DWORD di, DWORD count, const d3d_vsrc *src,
                       DWORD si, d3d_device *dev, DWORD flags) {
  if (!dev)
    return DDERR_INVALIDPARAMS;
  if (di > vb->count || count > vb->count - di || si > src->count || count > src->count - si)
    return DDERR_INVALIDPARAMS;
  if (vb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  if (vb->optimized)
    return D3DERR_VERTEXBUFFEROPTIMIZED;
  return d3d_process_vertices(dev, src, si, count, op, vb->data, vb->fvf, di, flags);
}

/* Gives the description of the buffer. */
static HRESULT STDMETHODCALLTYPE vb_GetVertexBufferDesc(IDirect3DVertexBuffer FAR *This,
                                                        LPD3DVERTEXBUFFERDESC desc) {
  d3d_vbuf *vb = VB(This);
  if (!desc || desc->dwSize < sizeof(*desc))
    return DDERR_INVALIDPARAMS;
  desc->dwCaps = vb->caps;
  desc->dwFVF = vb->fvf;
  desc->dwNumVertices = vb->count;
  return D3D_OK;
}

/* Marks the buffer as optimized. After this, Lock fails. The vertices
 * stay as they are. */
static HRESULT STDMETHODCALLTYPE vb_Optimize(IDirect3DVertexBuffer FAR *This,
                                             LPDIRECT3DDEVICE3 d, DWORD flags) {
  d3d_vbuf *vb = VB(This);
  (void)d;
  (void)flags;
  if (vb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  if (vb->optimized)
    return D3DERR_VERTEXBUFFEROPTIMIZED;
  vb->optimized = 1;
  vb->caps |= D3DVBCAPS_OPTIMIZED;
  return D3D_OK;
}

static const IDirect3DVertexBufferVtbl vb_vtbl = {
    vb_QueryInterface,  vb_AddRef,  vb_Release,           vb_Lock,
    vb_Unlock,          vb_ProcessVertices, vb_GetVertexBufferDesc, vb_Optimize};

/* ---- IDirect3DVertexBuffer7 ---- */

/* Gives an interface of the buffer. */
static HRESULT STDMETHODCALLTYPE vb7_QueryInterface(IDirect3DVertexBuffer7 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  return vb_QueryInterface(&VB7(This)->iface, riid, ppv);
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE vb7_AddRef(IDirect3DVertexBuffer7 FAR *This) {
  return vb_AddRef(&VB7(This)->iface);
}

/* Removes a reference. */
static ULONG STDMETHODCALLTYPE vb7_Release(IDirect3DVertexBuffer7 FAR *This) {
  return vb_Release(&VB7(This)->iface);
}

/* Gives the address and the size of the vertices. */
static HRESULT STDMETHODCALLTYPE vb7_Lock(IDirect3DVertexBuffer7 FAR *This, DWORD flags,
                                          LPVOID FAR *ptr, LPDWORD size) {
  return vb_Lock(&VB7(This)->iface, flags, ptr, size);
}

/* Removes one lock. */
static HRESULT STDMETHODCALLTYPE vb7_Unlock(IDirect3DVertexBuffer7 FAR *This) {
  return vb_Unlock(&VB7(This)->iface);
}

/* Transforms (and lights) count vertices of the buffer src, from the
 * vertex si, into this buffer, from the vertex di. */
static HRESULT STDMETHODCALLTYPE vb7_ProcessVertices(IDirect3DVertexBuffer7 FAR *This, DWORD op,
                                                     DWORD di, DWORD count,
                                                     LPDIRECT3DVERTEXBUFFER7 src, DWORD si,
                                                     LPDIRECT3DDEVICE7 d, DWORD flags) {
  d3d_vbuf *sb = d3d_vbuf_from(src);
  d3d_vsrc s;
  if (!sb)
    return DDERR_INVALIDPARAMS;
  if (sb->locked)
    return D3DERR_VERTEXBUFFERLOCKED;
  d3d_vsrc_fvf(&s, sb->fvf, sb->data, sb->count);
  return process(VB7(This), op, di, count, &s, si, d3d_device_from7(d), flags);
}

/* Gives the description of the buffer. */
static HRESULT STDMETHODCALLTYPE vb7_GetVertexBufferDesc(IDirect3DVertexBuffer7 FAR *This,
                                                         LPD3DVERTEXBUFFERDESC desc) {
  return vb_GetVertexBufferDesc(&VB7(This)->iface, desc);
}

/* Marks the buffer as optimized. */
static HRESULT STDMETHODCALLTYPE vb7_Optimize(IDirect3DVertexBuffer7 FAR *This,
                                              LPDIRECT3DDEVICE7 d, DWORD flags) {
  (void)d;
  return vb_Optimize(&VB7(This)->iface, NULL, flags);
}

/* Transforms (and lights) count vertices of the arrays d (the format
 * fvf), from the vertex 0, into this buffer, from the vertex di. */
static HRESULT STDMETHODCALLTYPE vb7_ProcessVerticesStrided(IDirect3DVertexBuffer7 FAR *This,
                                                            DWORD op, DWORD di, DWORD count,
                                                            LPD3DDRAWPRIMITIVESTRIDEDDATA d,
                                                            DWORD fvf, LPDIRECT3DDEVICE7 dev,
                                                            DWORD flags) {
  d3d_vsrc s;
  HRESULT hr = d3d_vsrc_strided(&s, fvf, d, count);
  if (FAILED(hr))
    return hr;
  return process(VB7(This), op, di, count, &s, 0, d3d_device_from7(dev), flags);
}

static const IDirect3DVertexBuffer7Vtbl vb7_vtbl = {
    vb7_QueryInterface,      vb7_AddRef,   vb7_Release,         vb7_Lock,
    vb7_Unlock,              vb7_ProcessVertices, vb7_GetVertexBufferDesc, vb7_Optimize,
    vb7_ProcessVerticesStrided};

/* Gives the vertex buffer of an IDirect3DVertexBuffer or
 * IDirect3DVertexBuffer7 pointer, or NULL. */
d3d_vbuf *d3d_vbuf_from(const void FAR *p) {
  const IDirect3DVertexBuffer FAR *i = (const IDirect3DVertexBuffer FAR *)p;
  if (!i)
    return NULL;
  if (i->lpVtbl == (const void *)&vb_vtbl)
    return VB(i);
  if (i->lpVtbl == (const void *)&vb7_vtbl)
    return VB7(i);
  return NULL;
}

/* Makes a vertex buffer. */
HRESULT d3d_vbuf_create(const D3DVERTEXBUFFERDESC *desc, int v7, void **out) {
  d3d_vbuf *vb;
  DWORD stride;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!desc || desc->dwSize < sizeof(*desc) || !desc->dwNumVertices ||
      desc->dwNumVertices > VB_MAX_VERTICES)
    return DDERR_INVALIDPARAMS;
  stride = d3d_fvf_size(desc->dwFVF);
  if (!stride)
    return D3DERR_INVALIDVERTEXFORMAT;
  vb = (d3d_vbuf *)calloc(1, sizeof(*vb));
  if (!vb)
    return E_OUTOFMEMORY;
  vb->data = (BYTE *)calloc(desc->dwNumVertices, stride);
  if (!vb->data) {
    free(vb);
    return D3DERR_VBUF_CREATE_FAILED;
  }
  vb->iface.lpVtbl = (void *)&vb_vtbl; /* const in some headers only */
  vb->iface7.lpVtbl = (void *)&vb7_vtbl;
  vb->ref = 1;
  vb->caps = desc->dwCaps & ~(DWORD)D3DVBCAPS_OPTIMIZED;
  vb->fvf = desc->dwFVF;
  vb->count = desc->dwNumVertices;
  vb->stride = stride;
  if (v7)
    *out = &vb->iface7;
  else
    *out = &vb->iface;
  return D3D_OK;
}
