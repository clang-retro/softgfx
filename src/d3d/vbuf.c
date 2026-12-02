/* vbuf.c - the IDirect3DVertexBuffer interface of softgfx (DirectX 6).
 *
 * A vertex buffer keeps vertices of one flexible vertex format in
 * system memory. A device draws them with DrawPrimitiveVB and
 * DrawIndexedPrimitiveVB. ProcessVertices transforms and lights the
 * vertices of one buffer into a buffer of screen vertices.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The largest number of vertices in a buffer. */
#define VB_MAX_VERTICES 0x100000UL

/* Gives the object of an IDirect3DVertexBuffer pointer. */
#define VB(p) ((d3d_vbuf *)(void *)(p))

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

/* Gives the vertex buffer of an interface pointer, or NULL. */
d3d_vbuf *d3d_vbuf_from(const void FAR *p) {
  const IDirect3DVertexBuffer FAR *i = (const IDirect3DVertexBuffer FAR *)p;
  if (!i || i->lpVtbl != (const void *)&vb_vtbl)
    return NULL;
  return VB(i);
}

/* Makes a vertex buffer. */
HRESULT d3d_vbuf_create(const D3DVERTEXBUFFERDESC *desc, LPDIRECT3DVERTEXBUFFER FAR *out) {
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
  vb->ref = 1;
  vb->caps = desc->dwCaps & ~(DWORD)D3DVBCAPS_OPTIMIZED;
  vb->fvf = desc->dwFVF;
  vb->count = desc->dwNumVertices;
  vb->stride = stride;
  *out = &vb->iface;
  return D3D_OK;
}
