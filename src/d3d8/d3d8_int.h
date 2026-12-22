/* d3d8_int.h - the internal objects of softgfx Direct3D 8.
 *
 * The interfaces of Direct3D 8 call the core of Direct3D 8 and 9
 * (d3dcore.h). The core objects of the resources are the objects of the
 * interfaces. The device has its own object (d3d8_device), because it
 * keeps the states of Direct3D 8 that the core does not have: the vertex
 * shader, the streams, the indices and the shaders.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3D8_INT_H
#define SGFX_D3D8_INT_H

#include "../../include/d3d8.h"
#include "../d3d/d3dcore.h"

/* A stream source: the vertex buffer (one reference) and its stride. */
typedef struct d3d8_stream {
  d3dc_res *vb;
  UINT stride;
} d3d8_stream;

/* One value of a vertex shader declaration: the stream, the offset in
 * the vertex, the type (D3DVSDT_) and the input register (D3DVSDE_). */
typedef struct d3d8_decl_elem {
  UINT stream, offset;
  int type, reg;
} d3d8_decl_elem;

/* A vertex shader: its declaration and, for a programmable shader, the
 * shader of the core (shader.c), which keeps the function. */
typedef struct d3d8_vshader {
  DWORD *decl;          /* a copy of the declaration tokens */
  DWORD decl_size;      /* in bytes */
  d3dc_shader *sh;      /* NULL for the fixed function */
  d3d8_decl_elem *elems;
  UINT nelems;
} d3d8_vshader;

/* A pixel shader: the shader of the core. */
typedef struct d3d8_pshader {
  d3dc_shader *sh;
} d3d8_pshader;

/* The number of vertex shader constants of Direct3D 8 (vs_1_1), and of
 * pixel shader constants (ps_1_x). */
#define D3D8_VS_CONSTS D3DC_VS_CONSTS
#define D3D8_PS_CONSTS D3DC_PS_CONSTS

/* The states of Direct3D 8 that the core does not keep. A state block
 * keeps a copy (d3d8_sb). */
typedef struct d3d8_state {
  DWORD vs;                       /* the vertex shader handle or FVF code */
  DWORD ps;                       /* the pixel shader handle */
  d3d8_stream streams[D3DC_STREAMS];
  d3dc_res *ib;                   /* one reference */
  UINT base;                      /* the base vertex index of SetIndices */
  float vsc[D3D8_VS_CONSTS][4];
  float psc[D3D8_PS_CONSTS][4];
} d3d8_state;

/* The device: IDirect3DDevice8. */
typedef struct d3d8_device {
  const IDirect3DDevice8Vtbl *lpVtbl;
  d3dc_device *core;
  IDirect3D8 *d3d;                /* one reference */
  D3DDEVICE_CREATION_PARAMETERS cp;
  d3d8_state st;
  d3d8_vshader **vshaders;        /* handle (i << 1) | 1 is entry i - 1 */
  UINT nvshaders;
  d3d8_pshader **pshaders;        /* handle i is entry i - 1 */
  UINT npshaders;
  struct d3d8_sb *rec;            /* the data of the recorded block */
  BOOL cursor_shown;
} d3d8_device;

/* The vtables of the resources (res8.c). */
extern const d3dc_vtbls d3d8_vtbls;

/* Gives the core object of an interface pointer of the kind, or NULL. */
d3dc_res *d3d8_res(const void *p);
d3dc_surf *d3d8_surf(const void *p);

/* Gives the back buffer i of the swap chain s with a reference. */
HRESULT d3d8_back_buffer(d3dc_swap *s, UINT i, D3DBACKBUFFER_TYPE type, IDirect3DSurface8 **out);

/* Fills d3dc_present from the presentation parameters of Direct3D 8.
 * Gives 0 when they are not correct. */
int d3d8_present_params(d3dc_present *out, const D3DPRESENT_PARAMETERS *pp);

/* Fills the device capabilities of softgfx. */
void d3d8_caps(D3DCAPS8 *caps, D3DDEVTYPE type);

/* Makes a device (device8.c). */
HRESULT d3d8_device_create(IDirect3D8 *d3d, D3DDEVTYPE type, HWND focus, DWORD flags,
                           D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **out);

#endif
