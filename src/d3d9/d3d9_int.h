/* d3d9_int.h - the internal objects of softgfx Direct3D 9 and 9Ex.
 *
 * The interfaces of Direct3D 9 call the core of Direct3D 8 and 9
 * (d3dcore.h), as the interfaces of Direct3D 8 do. The core objects of
 * the resources are the objects of the interfaces. The device has its
 * own object (d3d9_device), because it keeps the states of Direct3D 9
 * that the core does not have: the vertex declaration, the streams, the
 * indices, the shaders and their constants, the sampler states and the
 * textures of the samplers that the core does not have.
 *
 * Direct3D 9Ex adds methods at the end of the interfaces, so one object
 * and one vtable serve the two versions. The ex field of the objects
 * tells if QueryInterface gives the Ex interface.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3D9_INT_H
#define SGFX_D3D9_INT_H

#include "../../include/d3d9.h"
#include "../d3d/d3dcore.h"

/* A program calls a method of Direct3D 9 through the vtable of an
 * interface or of its base interface (IDirect3D9 or IDirect3D9Ex,
 * IDirect3DResource9 or IDirect3DTexture9). The type of the call is then
 * not the type of the function, and the clang function sanitizer stops
 * the program. Each source file puts its methods between
 * D3D9_METHODS_BEGIN and D3D9_METHODS_END to remove that check. */
#if defined(__clang__)
#define D3D9_METHODS_BEGIN                                                                         \
  _Pragma("clang attribute push(__attribute__((no_sanitize(\"function\"))), apply_to = function)")
#define D3D9_METHODS_END _Pragma("clang attribute pop")
#else
#define D3D9_METHODS_BEGIN
#define D3D9_METHODS_END
#endif

/* The samplers: 0 to 15 for the pixel shader, then the displacement map
 * sampler and the 4 vertex texture samplers (D3DDMAPSAMPLER and up). */
#define D3D9_PS_SAMPLERS 16
/* The render targets (NumSimultaneousRTs). */
#define D3D9_RTS 4
#define D3D9_SAMPLERS (D3D9_PS_SAMPLERS + 5)
/* The number of sampler states (D3DSAMP_DMAPOFFSET + 1). */
#define D3D9_SAMP_STATES 14
/* The number of shader constants: floats of the vertex shader and of
 * the pixel shader, integers and booleans. */
#define D3D9_VS_CONSTS 256
#define D3D9_PS_CONSTS 224
#define D3D9_INT_CONSTS 16
#define D3D9_BOOL_CONSTS 16

/* The objects that have a device reference and nothing else of the
 * core: the vertex declarations, the shaders, the queries and the state
 * blocks. They start with this header. The program has ref references,
 * and the device states have bind references. The object keeps its
 * device reference while ref is not 0, and lives while ref or bind is
 * not 0, so that a bound object does not keep the device alive. */
typedef struct d3d9_child {
  const void *lpVtbl;
  ULONG ref, bind;
  d3dc_device *dev;
  void (*destroy)(struct d3d9_child *c); /* frees the object */
} d3d9_child;

/* A vertex declaration: its elements without D3DDECL_END, and the FVF
 * code that made it (SetFVF), or 0. */
typedef struct d3d9_decl {
  d3d9_child c;
  D3DVERTEXELEMENT9 *elems;
  UINT n;
  DWORD fvf;
} d3d9_decl;

/* A vertex shader or a pixel shader: the shader of the core. */
typedef struct d3d9_shader {
  d3d9_child c;
  d3dc_shader *sh;
} d3d9_shader;

/* A query. */
typedef struct d3d9_query {
  d3d9_child c;
  D3DQUERYTYPE type;
  unsigned gl;  /* the softgl query of an occlusion query, or 0 */
  int issued;   /* 1 after Issue(D3DISSUE_END) */
  int begun;    /* 1 between Issue(D3DISSUE_BEGIN) and Issue(D3DISSUE_END) */
  UINT64 value; /* the result of a timestamp query */
} d3d9_query;

/* A state block: the token of the core block. */
typedef struct d3d9_sblock {
  d3d9_child c;
  DWORD token;
} d3d9_sblock;

/* A stream source: the vertex buffer (one reference), the offset of the
 * first vertex, the stride and the frequency (SetStreamSourceFreq). */
typedef struct d3d9_stream {
  d3dc_res *vb;
  UINT offset, stride, freq;
} d3d9_stream;

/* The states of Direct3D 9 that the core does not keep. A state block
 * keeps a copy (d3d9_sb in device9.c). The objects have one reference
 * each. */
typedef struct d3d9_state {
  d3d9_decl *decl;
  DWORD fvf;
  d3d9_shader *vs, *ps;
  d3d9_stream streams[D3DC_STREAMS];
  d3dc_res *ib;
  float vsc[D3D9_VS_CONSTS][4];
  int vsi[D3D9_INT_CONSTS][4];
  BOOL vsb[D3D9_BOOL_CONSTS];
  float psc[D3D9_PS_CONSTS][4];
  int psi[D3D9_INT_CONSTS][4];
  BOOL psb[D3D9_BOOL_CONSTS];
  DWORD samp[D3D9_SAMPLERS][D3D9_SAMP_STATES];
  d3dc_res *tex[D3D9_SAMPLERS]; /* the samplers that the core does not
                                   have (D3DC_STAGES and up) */
  RECT scissor;
} d3d9_state;

/* The device: IDirect3DDevice9 and IDirect3DDevice9Ex. */
typedef struct d3d9_device {
  const IDirect3DDevice9ExVtbl *lpVtbl;
  d3dc_device *core;
  IDirect3D9Ex *d3d; /* one reference */
  int ex;            /* made by CreateDeviceEx */
  D3DDEVICE_CREATION_PARAMETERS cp;
  d3d9_state st;
  struct d3d9_sb *rec; /* the data of the recorded block */
  BOOL cursor_shown;
  BOOL sw_vp;          /* SetSoftwareVertexProcessing */
  float npatch;        /* SetNPatchMode */
  INT gpu_priority;
  UINT max_latency;
  UINT present_count;
} d3d9_device;

/* The vtables of the resources (res9.c). */
extern const d3dc_vtbls d3d9_vtbls;

/* Gives the core object of an interface pointer of the kind, or NULL. */
d3dc_res *d3d9_res(const void *p);
d3dc_surf *d3d9_surf(const void *p);

/* Gives the back buffer i of the swap chain s with a reference. */
HRESULT d3d9_back_buffer(d3dc_swap *s, UINT i, D3DBACKBUFFER_TYPE type, IDirect3DSurface9 **out);
/* Writes the presentation parameters of a swap chain. */
void d3d9_give_params(const d3dc_swap *s, D3DPRESENT_PARAMETERS *pp);
/* Counts a present of the device of the core device d (for
 * GetLastPresentCount). */
void d3d9_count_present(d3dc_device *d);
/* Gives the present count of the device of the core device d. */
UINT d3d9_present_count(d3dc_device *d);

/* Makes the levels of an automatic mipmap texture from level 0. */
void d3d9_gen_mips(d3dc_res *t);

/* Fills d3dc_present from the presentation parameters of Direct3D 9.
 * ex allows the swap effects of 9Ex. Gives 0 when they are not
 * correct. */
int d3d9_present_params(d3dc_present *out, const D3DPRESENT_PARAMETERS *pp, int ex);

/* Fills the device capabilities of softgfx. */
void d3d9_caps(D3DCAPS9 *caps, D3DDEVTYPE type);

/* Fills the current display mode in the form of 9Ex. */
void d3d9_mode_ex(D3DDISPLAYMODEEX *m, D3DDISPLAYROTATION *rot);

/* Makes a device (device9.c). */
HRESULT d3d9_device_create(IDirect3D9Ex *d3d, D3DDEVTYPE type, HWND focus, DWORD flags,
                           D3DPRESENT_PARAMETERS *pp, int ex, IDirect3DDevice9Ex **out);

#endif
