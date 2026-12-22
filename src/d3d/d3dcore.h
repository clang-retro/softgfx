/* d3dcore.h - the core of Direct3D 8 and 9 in softgfx.
 *
 * Direct3D 8 and 9 use the device of DirectX 7 (d3d_int.h) to draw. The
 * headers of the two versions (d3d8types.h, d3d9types.h) and the headers
 * of DirectX 7 (d3dtypes.h) use the same names for different types, so
 * a file cannot include them together. This header is the border: it
 * includes only sgfx_win.h, and it gives the objects and the functions
 * that the two versions share. core.c and coreres.c implement it with
 * the DirectX 7 headers. The libraries libsgfx-d3d8.a and libsgfx-d3d9.a
 * implement the COM interfaces with it.
 *
 * The functions use the numbers of Direct3D 8 and 9: the formats
 * (D3DFORMAT), the render states, the texture stage states, the
 * transform states and the resource types. The structures of the
 * viewport, the material and the light have the layout of D3DVIEWPORT8,
 * D3DMATERIAL8 and D3DLIGHT8, which Direct3D 9 also uses.
 *
 * Each object with an interface starts with lpVtbl, so that the
 * interface pointer of the version is the core object.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3DCORE_H
#define SGFX_D3DCORE_H

#include <stdint.h>
#include "../../include/sgfx_win.h"

typedef struct d3dc_device d3dc_device;
typedef struct d3dc_res d3dc_res;
typedef struct d3dc_surf d3dc_surf;
typedef struct d3dc_swap d3dc_swap;
typedef struct d3dc_priv d3dc_priv;

/* The kinds of resources (the values of D3DRESOURCETYPE). */
#define D3DC_SURFACE 1
#define D3DC_VOLUME 2
#define D3DC_TEXTURE 3
#define D3DC_VOLUMETEXTURE 4
#define D3DC_CUBETEXTURE 5
#define D3DC_VERTEXBUFFER 6
#define D3DC_INDEXBUFFER 7

/* The usage flags (D3DUSAGE_) and pools (D3DPOOL_) that the core uses. */
#define D3DC_USAGE_RENDERTARGET 0x1
#define D3DC_USAGE_DEPTHSTENCIL 0x2
#define D3DC_USAGE_DYNAMIC 0x200
#define D3DC_POOL_DEFAULT 0
#define D3DC_POOL_MANAGED 1
#define D3DC_POOL_SYSTEMMEM 2
#define D3DC_POOL_SCRATCH 3

/* The lock flags (D3DLOCK_) that the core uses. */
#define D3DC_LOCK_READONLY 0x10
#define D3DC_LOCK_NO_DIRTY_UPDATE 0x8000

/* The index formats. */
#define D3DC_FMT_INDEX16 101
#define D3DC_FMT_INDEX32 102

/* The errors of Direct3D 8 and 9. */
#define D3DC_ERR(code) MAKE_HRESULT(1, 0x876, code)
#define D3DC_INVALIDCALL D3DC_ERR(2156)
#define D3DC_NOTAVAILABLE D3DC_ERR(2154)
#define D3DC_NOTFOUND D3DC_ERR(2150)
#define D3DC_MOREDATA D3DC_ERR(2151)
#define D3DC_OUTOFVIDEOMEMORY D3DC_ERR(380)
#define D3DC_UNSUPPORTEDCOLOROPERATION D3DC_ERR(2073)
#define D3DC_TOOMANYOPERATIONS D3DC_ERR(2077)

/* The largest sizes of the textures of softgl. */
#define D3DC_MAX_TEXTURE 1024
#define D3DC_MAX_CUBE 1024
#define D3DC_MAX_VOLUME 256
/* The number of texture stages that the program can set, and the number
 * that softgl can use in one pass. */
#define D3DC_STAGES 8
#define D3DC_GL_STAGES 8
/* The number of lights that softgl can use at one time, and of user
 * clip planes. */
#define D3DC_MAX_LIGHTS 8
#define D3DC_MAX_CLIP 6
/* The number of vertex streams. */
#define D3DC_STREAMS 16

/* The presentation parameters of a swap chain. Each version fills them
 * from its D3DPRESENT_PARAMETERS. */
typedef struct d3dc_present {
  UINT width, height;  /* 0: the size of the client area of hwnd */
  uint32_t format;     /* the back buffer format (D3DFORMAT) */
  UINT count;          /* the number of back buffers */
  UINT swap_effect;    /* D3DSWAPEFFECT */
  HWND hwnd;           /* the window, or NULL for the focus window */
  BOOL windowed;
  BOOL auto_ds;        /* make a depth stencil surface */
  uint32_t ds_format;
  DWORD flags;         /* D3DPRESENTFLAG_ */
  UINT interval;       /* the presentation interval */
} d3dc_present;

/* A 2D surface or a volume: a standalone surface or a level of a
 * texture. A render target or a depth stencil surface has a DirectDraw
 * surface (dds) that has its pixels. */
struct d3dc_surf {
  const void *lpVtbl;
  ULONG ref;           /* the references of a standalone surface */
  d3dc_device *dev;    /* one reference for a standalone surface */
  d3dc_res *owner;     /* the texture of a level, or NULL */
  int kind;            /* D3DC_SURFACE or D3DC_VOLUME */
  uint32_t format;
  DWORD usage;
  uint32_t pool;
  UINT width, height, depth;
  UINT level, face;
  BOOL lockable;
  uint8_t *bits;       /* the pixels */
  long pitch, slice;   /* the bytes of a row (of 4 rows of blocks for DXT)
                          and of a slice */
  void *dds;           /* the dd_surface, or NULL */
  void *mem;           /* the memory that the surface owns, or NULL */
  int locked;
  DWORD lock_flags;    /* the flags of the lock */
  void *dc;            /* d3dc_surf_get_dc: the sgfx_bits_dc, or NULL */
  void *container;     /* the swap chain of a back buffer, or NULL */
  int implicit;        /* D3DC_IMPLICIT_ for a surface of the device */
  d3dc_priv *priv;
};

/* The surfaces that the device makes and frees: a back buffer gives its
 * references to its swap chain, and the automatic depth stencil surface
 * gives its references to the device. Such a surface keeps no reference
 * of the device, so the device can be freed. */
#define D3DC_IMPLICIT_SWAP 1
#define D3DC_IMPLICIT_DEVICE 2

/* A resource with an interface: a texture, a cube texture, a volume
 * texture, a vertex buffer or an index buffer. */
struct d3dc_res {
  const void *lpVtbl;
  ULONG ref;
  d3dc_device *dev;    /* one reference */
  int kind;
  uint32_t format;
  DWORD usage;
  uint32_t pool;
  /* A texture. */
  UINT width, height, depth, levels, faces;
  d3dc_surf **sub;     /* faces * levels; sub[face * levels + level] */
  unsigned long serial; /* changes after each change of the texels */
  unsigned gl;         /* the softgl texture, or 0 */
  unsigned long gl_serial; /* the serial of the texels of gl */
  int gl_valid;
  int gl_srgb;         /* 1 when gl has the sRGB formats (D3DSAMP_SRGBTEXTURE) */
  DWORD lod, priority;
  /* Direct3D 9: the texture makes its levels from level 0
   * (D3DUSAGE_AUTOGENMIPMAP), with the filter autogen_filter. */
  int autogen;
  DWORD autogen_filter;
  /* A buffer. */
  uint8_t *data;
  UINT size;
  DWORD fvf;           /* the vertex format of a vertex buffer */
  int locked;
  d3dc_priv *priv;
};

/* A swap chain: a back buffer and the window that shows it. */
struct d3dc_swap {
  const void *lpVtbl;
  ULONG ref;           /* the references of an additional swap chain */
  d3dc_device *dev;    /* one reference for an additional swap chain */
  d3dc_present pp;
  d3dc_surf *back;     /* the back buffer (softgfx keeps one) */
  int implicit;        /* the swap chain of the device */
};

/* One value of the vertices of a draw: its address, its stride, its
 * type (D3DDECLTYPE: 0 to 3 are 1 to 4 floats, 4 is D3DCOLOR, 5 is
 * UBYTE4, 6 and 7 are SHORT2 and SHORT4; a vertex shader also reads the
 * types 8 to 16 of Direct3D 9), its usage (D3DDECLUSAGE) and its usage
 * index. */
typedef struct d3dc_elem {
  const uint8_t *data;
  UINT stride;
  int type;
  int usage;
  int index;
} d3dc_elem;

#define D3DC_TYPE_FLOAT1 0
#define D3DC_TYPE_FLOAT4 3
#define D3DC_TYPE_COLOR 4
#define D3DC_USAGE_POSITION 0
#define D3DC_USAGE_BLENDWEIGHT 1
#define D3DC_USAGE_BLENDINDICES 2
#define D3DC_USAGE_NORMAL 3
#define D3DC_USAGE_PSIZE 4
#define D3DC_USAGE_TEXCOORD 5
#define D3DC_USAGE_POSITIONT 9
#define D3DC_USAGE_COLOR 10
#define D3DC_MAX_ELEMS 16

/* The vtables of the interfaces of a version. The core puts them in the
 * objects that it makes. */
typedef struct d3dc_vtbls {
  const void *surface, *volume, *texture, *cube, *volume_texture, *vertex_buffer, *index_buffer,
      *swap_chain;
} d3dc_vtbls;

/* ---- Devices (core.c) ---- */

/* Makes a device for the focus window focus with the presentation
 * parameters pp. iface is the object of the interface of the version,
 * and on_free frees it after the last reference of the device. Gives
 * D3D_OK and the device with one reference in *out. */
HRESULT d3dc_device_create(void *iface, void (*on_free)(void *iface), const d3dc_vtbls *vt,
                           HWND focus, const d3dc_present *pp, d3dc_device **out);
/* Adds or removes a reference of the device. */
ULONG d3dc_device_addref(d3dc_device *d);
ULONG d3dc_device_release(d3dc_device *d);
/* Gives the interface object of the version. */
void *d3dc_device_iface(d3dc_device *d);
/* The state of a version in a state block (Direct3D 8 and 9: the
 * streams, the indices and the shaders). The device calls these
 * functions for each block. */
typedef struct d3dc_sb_ext {
  /* Makes the data of a block of the type t (D3DSBT_, 0 for a recorded
   * block). Gives NULL on failure. */
  void *(*create)(void *user, DWORD t);
  /* Copies the values of the device to the data. */
  void (*capture)(void *user, void *data);
  /* Sets the values of the data in the device. */
  void (*apply)(void *user, void *data);
  /* Frees the data. */
  void (*destroy)(void *user, void *data);
} d3dc_sb_ext;
/* Sets the functions of the state of the version in the state blocks. */
void d3dc_device_sb_ext(d3dc_device *d, const d3dc_sb_ext *ext, void *user);
/* Gives the implicit swap chain. */
d3dc_swap *d3dc_device_swap(d3dc_device *d);
/* Changes the presentation parameters (Reset). The implicit swap chain
 * gets new buffers, and the states go back to their defaults. */
HRESULT d3dc_device_reset(d3dc_device *d, const d3dc_present *pp);

/* Makes an additional swap chain with one reference. */
HRESULT d3dc_swap_create(d3dc_device *d, const d3dc_present *pp, d3dc_swap **out);
ULONG d3dc_swap_addref(d3dc_swap *s);
ULONG d3dc_swap_release(d3dc_swap *s);
/* Shows the back buffer of the swap chain s in its window. src and dst
 * are the rectangles (NULL for all); hwnd replaces the window when it
 * is not NULL. */
HRESULT d3dc_swap_present(d3dc_swap *s, const RECT *src, const RECT *dst, HWND hwnd);
/* Copies the last frame of the device to the surface dst (an
 * A8R8G8B8 surface of the size of the display or window). */
HRESULT d3dc_front_buffer(d3dc_device *d, d3dc_surf *dst);

/* The render target and the depth stencil surface. ds can be NULL. */
HRESULT d3dc_set_targets(d3dc_device *d, d3dc_surf *rt, d3dc_surf *ds);
d3dc_surf *d3dc_render_target(d3dc_device *d);
/* Direct3D 9 multiple render targets: sets the render target i (1 to
 * 3) to rt, or removes it (NULL). A draw writes the color output i of
 * the pixel shader (oC#) to render target i. rt must have the size of
 * render target 0. */
HRESULT d3dc_set_render_target(d3dc_device *d, DWORD i, d3dc_surf *rt);
/* Gives the render target i (0 to 3, no reference), or NULL. */
d3dc_surf *d3dc_get_render_target(d3dc_device *d, DWORD i);
d3dc_surf *d3dc_depth_stencil(d3dc_device *d);

HRESULT d3dc_begin_scene(d3dc_device *d);
HRESULT d3dc_end_scene(d3dc_device *d);
/* Clears count rectangles (D3DRECT: x1, y1, x2, y2) of the viewport. */
HRESULT d3dc_clear(d3dc_device *d, DWORD count, const void *rects, DWORD flags, DWORD color,
                   float z, DWORD stencil);

/* The states. t is the number of Direct3D 8 and 9. The setters change
 * the state block that the device records, when it records one. */
HRESULT d3dc_set_rs(d3dc_device *d, DWORD t, DWORD v);
HRESULT d3dc_get_rs(d3dc_device *d, DWORD t, DWORD *v);
HRESULT d3dc_set_tss(d3dc_device *d, DWORD stage, DWORD t, DWORD v);
HRESULT d3dc_get_tss(d3dc_device *d, DWORD stage, DWORD t, DWORD *v);
HRESULT d3dc_set_transform(d3dc_device *d, DWORD t, const float *m);
HRESULT d3dc_get_transform(d3dc_device *d, DWORD t, float *m);
HRESULT d3dc_multiply_transform(d3dc_device *d, DWORD t, const float *m);
HRESULT d3dc_set_viewport(d3dc_device *d, const void *vp);
HRESULT d3dc_get_viewport(d3dc_device *d, void *vp);
HRESULT d3dc_set_material(d3dc_device *d, const void *m);
HRESULT d3dc_get_material(d3dc_device *d, void *m);
HRESULT d3dc_set_light(d3dc_device *d, DWORD i, const void *l);
HRESULT d3dc_get_light(d3dc_device *d, DWORD i, void *l);
HRESULT d3dc_light_enable(d3dc_device *d, DWORD i, BOOL on);
HRESULT d3dc_get_light_enable(d3dc_device *d, DWORD i, BOOL *on);
HRESULT d3dc_set_clip_plane(d3dc_device *d, DWORD i, const float *p);
HRESULT d3dc_get_clip_plane(d3dc_device *d, DWORD i, float *p);
/* The clip status: the union and the intersection of the D3DCS_ flags. */
HRESULT d3dc_set_clip_status(d3dc_device *d, DWORD uni, DWORD inter);
HRESULT d3dc_get_clip_status(d3dc_device *d, DWORD *uni, DWORD *inter);
/* The texture of a stage (NULL for none). get gives no reference. */
HRESULT d3dc_set_texture(d3dc_device *d, DWORD stage, d3dc_res *t);
d3dc_res *d3dc_get_texture(d3dc_device *d, DWORD stage);
/* The scissor rectangle of Direct3D 9. SetRenderTarget makes it the
 * full render target. */
HRESULT d3dc_set_scissor(d3dc_device *d, const RECT *r);
HRESULT d3dc_get_scissor(d3dc_device *d, RECT *r);
/* The occlusion queries of Direct3D 9: a query counts the samples that
 * the draws write between its begin and its end. create gives 0 on
 * failure. */
unsigned d3dc_query_create(d3dc_device *d);
void d3dc_query_free(d3dc_device *d, unsigned q);
HRESULT d3dc_query_mark(d3dc_device *d, unsigned q, int begin);
HRESULT d3dc_query_result(d3dc_device *d, unsigned q, DWORD *samples);
/* Gives D3D_OK and 1 pass when softgfx can draw with the stages. */
HRESULT d3dc_validate(d3dc_device *d, DWORD *passes);

/* The state blocks. */
HRESULT d3dc_sb_begin(d3dc_device *d);
HRESULT d3dc_sb_end(d3dc_device *d, DWORD *token);
HRESULT d3dc_sb_apply(d3dc_device *d, DWORD token);
HRESULT d3dc_sb_capture(d3dc_device *d, DWORD token);
HRESULT d3dc_sb_delete(d3dc_device *d, DWORD token);
HRESULT d3dc_sb_create(d3dc_device *d, DWORD type, DWORD *token);
/* Gives 1 while the device records a state block. */
int d3dc_sb_recording(d3dc_device *d);

/* The texture palettes (PALETTEENTRY: red, green, blue, flags). */
HRESULT d3dc_set_palette(d3dc_device *d, UINT n, const void *entries);
HRESULT d3dc_get_palette(d3dc_device *d, UINT n, void *entries);
HRESULT d3dc_set_current_palette(d3dc_device *d, UINT n);
HRESULT d3dc_get_current_palette(d3dc_device *d, UINT *n);

/* The gamma ramp (3 x 256 WORDs: red, green, blue). softgfx keeps it
 * and does not change the colors. */
void d3dc_set_gamma(d3dc_device *d, const WORD *ramp);
void d3dc_get_gamma(d3dc_device *d, WORD *ramp);

/* Gives the vertical blank status and the scan line. */
void d3dc_raster_status(d3dc_device *d, BOOL *in_vblank, UINT *line);

/* Draws a primitive (D3DPRIMITIVETYPE pt) of nverts vertices with the
 * values e (ne values). idx is NULL, or nidx indices of isize bytes. */
HRESULT d3dc_draw(d3dc_device *d, int pt, const d3dc_elem *e, int ne, UINT nverts,
                  const void *idx, int isize, UINT nidx);
/* Transforms and lights count vertices of e from the vertex first, and
 * writes them to the vertex buffer dst (its format has D3DFVF_XYZRHW),
 * from its vertex dst_first. */
HRESULT d3dc_process_vertices(d3dc_device *d, const d3dc_elem *e, int ne, UINT first,
                              UINT count, d3dc_res *dst, UINT dst_first, DWORD flags);
/* Gives the number of vertices (or indices) of prims primitives of the
 * type pt, or 0 when pt is not correct. */
UINT d3dc_prim_verts(int pt, UINT prims);
/* Fills e with the values of vertices of the format fvf at data with
 * the stride stride. Gives the number of values, or -1 when the format
 * is not correct. */
int d3dc_fvf_elems(DWORD fvf, const void *data, UINT stride, d3dc_elem *e);
/* Gives the size of a vertex of the format fvf, or 0. */
UINT d3dc_fvf_size(DWORD fvf);

/* ---- Shaders (shader.c) ---- */

/* A vertex shader or a pixel shader. softgfx changes a shader of shader
 * model 1 (vs_1_1, ps_1_1 to ps_1_4) into an ARB program of softgl, and
 * a shader of shader model 2 or 3 into a GLSL shader. */
typedef struct d3dc_shader d3dc_shader;

/* The key of a program of a shader. The 3 bits of the stage n (bits 3n
 * to 3n + 2) give its texture target and D3DC_SH_PROJ for a stage that
 * divides its texture coordinates by the last one (ps_1_1 to ps_1_3).
 * Bits 24 and 25 give the fog of a fragment program (0 none, 1 linear,
 * 2 exp, 3 exp2). D3DC_SH_FOGW makes the vertex program give w as the
 * fog distance (table fog). */
#define D3DC_SH_2D 0
#define D3DC_SH_CUBE 1
#define D3DC_SH_3D 2
#define D3DC_SH_PROJ 4
#define D3DC_SH_FOG_SHIFT 24
#define D3DC_SH_FOGW 0x04000000UL
/* The flags of a shader: it writes the point size (oPts), it writes
 * the depth (texm3x2depth, texdepth). */
#define D3DC_SH_PSIZE 0x1
#define D3DC_SH_DEPTH 0x2
/* The usage of a value of the vertices (d3dc_elem) that goes to the
 * input register index of the vertex shader. */
#define D3DC_USAGE_REGISTER 100
/* The number of constants of a vertex shader and of a pixel shader. */
#define D3DC_VS_CONSTS 96
#define D3DC_PS_CONSTS 8

/* Makes a shader of the function func: a vertex shader (pixel 0) or a
 * pixel shader (pixel 1). Gives D3DC_INVALIDCALL when the function is
 * not correct or softgfx does not have one of its instructions. */
HRESULT d3dc_shader_create(d3dc_device *d, const DWORD *func, int pixel, d3dc_shader **out);
/* Frees a shader. */
void d3dc_shader_free(d3dc_shader *s);
/* Gives the tokens of a shader and their size in bytes. */
const DWORD *d3dc_shader_func(const d3dc_shader *s, UINT *bytes);
/* Gives the D3DC_SH_ flags of a shader. */
DWORD d3dc_shader_flags(const d3dc_shader *s);
/* Gives the softgl program of a shader for a key, or 0. */
unsigned d3dc_shader_program(d3dc_shader *s, uint32_t key);
/* Gives the softgl attribute of the input register reg of a vertex
 * shader, or -1 when the shader does not read it. */
int d3dc_shader_input(const d3dc_shader *s, int reg);
/* Gives the input register of a vertex shader that a dcl instruction
 * (Direct3D 9) declares with the usage (D3DDECLUSAGE) and the usage
 * index, or -1. */
int d3dc_shader_dcl(const d3dc_shader *s, int usage, int index);
/* Writes the ARB program of a shader for a key to a new text that the
 * caller frees. Gives NULL when there is no memory. */
char *d3dc_shader_text(const d3dc_shader *s, uint32_t key);
/* A linked GLSL program of shaders of shader model 2 and 3, with the
 * locations of its uniforms (-1 for none): the float, integer and
 * boolean constants of the vertex shader (vc, vi, vb) and of the pixel
 * shader (pc, pi, pb), and the height of the render target (rth, for
 * vPos). nvc and npc give the number of float constants. */
typedef struct d3dc_glsl_link {
  unsigned prog;
  int vc, vi, vb, pc, pi, pb, rth;
  int nvc, npc;
} d3dc_glsl_link;
/* Gives 1 for a shader of shader model 2 or 3. softgfx changes it into
 * a GLSL shader. */
int d3dc_shader_glsl(const d3dc_shader *s);
/* Gives the texture unit (0 to 7) of the sampler n (0 to 15) of the
 * pixel shader ps. The samplers that ps reads (bit n for the sampler
 * n) are given by d3dc_shader_samplers. When ps reads a sampler of 8 to
 * 15, give its textures to the units with d3dc_set_unit_texture. */
int d3dc_shader_unit(const d3dc_shader *ps, int n);
uint32_t d3dc_shader_samplers(const d3dc_shader *ps);
/* For the next draw only: unit u (0 to 7) reads the texture t with the
 * stage states of unit u, changed by the n states types[i] = values[i]
 * (texture stage state numbers of Direct3D 8). d3dc_set_shaders
 * removes these changes. */
void d3dc_set_unit_texture(d3dc_device *d, DWORD u, d3dc_res *t, const BYTE *types,
                           const DWORD *values, UINT n);
/* Gives the linked GLSL program of a vertex shader and a pixel shader
 * (either can be NULL or of shader model 1: then that stage has no GLSL
 * shader) with their keys, or NULL. */
const d3dc_glsl_link *d3dc_glsl_program(d3dc_shader *vs, uint32_t vkey, d3dc_shader *ps,
                                        uint32_t pkey);
/* Sets the shaders of the next draws and their constants (4 floats
 * each). NULL is the fixed function. The device does not keep a
 * reference: the caller sets the shaders again before each draw. With
 * a vertex shader, the values of the draws have the usage
 * D3DC_USAGE_REGISTER. */
void d3dc_set_shaders(d3dc_device *d, d3dc_shader *vs, const float *vsc, UINT nvsc,
                      d3dc_shader *ps, const float *psc, UINT npsc);
/* Sets the integer constants (4 for each register) and the boolean
 * constants (16 registers each) of the shaders of the next draws, after
 * d3dc_set_shaders. NULL gives zeros. The shaders of shader model 2 and
 * 3 read them. */
void d3dc_set_shader_ib(d3dc_device *d, const int *vsi, const int *vsb, const int *psi,
                        const int *psb);

/* ---- Resources (coreres.c) ---- */

/* Makes a standalone surface: a render target (usage
 * D3DC_USAGE_RENDERTARGET), a depth stencil surface
 * (D3DC_USAGE_DEPTHSTENCIL) or an image surface (0). Gives one
 * reference. */
HRESULT d3dc_surf_create(d3dc_device *d, UINT w, UINT h, uint32_t format, DWORD usage,
                         uint32_t pool, BOOL lockable, d3dc_surf **out);
/* Adds or removes a reference. A level gives its references to its
 * texture. */
ULONG d3dc_surf_addref(d3dc_surf *s);
ULONG d3dc_surf_release(d3dc_surf *s);
/* Locks the rectangle r (NULL for all) or the box (left, top, front,
 * right, bottom, back; NULL for all) of s. Gives the address of the
 * first pixel and the pitches. */
HRESULT d3dc_surf_lock(d3dc_surf *s, const RECT *r, const UINT *box, DWORD flags, void **bits,
                       INT *pitch, INT *slice);
HRESULT d3dc_surf_unlock(d3dc_surf *s);
/* Gives a GDI DC (Win32 only) on the pixels of the 2D surface s of the
 * format D3DFMT_R5G6B5, X1R5G5B5, R8G8B8 or X8R8G8B8. s stays locked
 * until d3dc_surf_release_dc, which writes the pixels of the DC to s. */
HRESULT d3dc_surf_get_dc(d3dc_surf *s, HDC *hdc);
HRESULT d3dc_surf_release_dc(d3dc_surf *s);
/* Gives the bytes of the surface, for the descriptions. */
UINT d3dc_surf_size(const d3dc_surf *s);
/* Copies the rectangles r (NULL: all of src) of src to the points p
 * (NULL: the same places) of dst (CopyRects). The formats must be the
 * same. */
HRESULT d3dc_copy_rects(d3dc_surf *src, const RECT *r, UINT n, d3dc_surf *dst, const POINT *p);
/* Copies the rectangle sr of src to the rectangle dr of dst (NULL: all)
 * with format conversion and stretching (StretchRect of Direct3D 9). */
HRESULT d3dc_stretch_rect(d3dc_surf *src, const RECT *sr, d3dc_surf *dst, const RECT *dr,
                          int linear);
/* Fills the rectangle r (NULL: all) of s with the color c
 * (0xAARRGGBB, ColorFill of Direct3D 9). */
HRESULT d3dc_color_fill(d3dc_surf *s, const RECT *r, DWORD c);

/* Makes a texture (D3DC_TEXTURE: w x h, D3DC_CUBETEXTURE: w x w x 6
 * faces, D3DC_VOLUMETEXTURE: w x h x depth). levels 0 makes all the
 * levels. Gives one reference. */
HRESULT d3dc_tex_create(d3dc_device *d, int kind, UINT w, UINT h, UINT depth, UINT levels,
                        DWORD usage, uint32_t format, uint32_t pool, d3dc_res **out);
/* Gives a level surface of a texture (no reference), or NULL. */
d3dc_surf *d3dc_tex_level(d3dc_res *t, UINT face, UINT level);
/* Tells that the texels of t changed (AddDirtyRect). */
void d3dc_tex_dirty(d3dc_res *t);
/* Copies the levels of src to dst (UpdateTexture). */
HRESULT d3dc_update_texture(d3dc_res *src, d3dc_res *dst);

/* Makes a vertex buffer (D3DC_VERTEXBUFFER, fvf) or an index buffer
 * (D3DC_INDEXBUFFER, format) of size bytes. Gives one reference. */
HRESULT d3dc_buf_create(d3dc_device *d, int kind, UINT size, DWORD usage, DWORD fvf,
                        uint32_t format, uint32_t pool, d3dc_res **out);
HRESULT d3dc_buf_lock(d3dc_res *b, UINT off, UINT size, void **data);
HRESULT d3dc_buf_unlock(d3dc_res *b);

ULONG d3dc_res_addref(d3dc_res *r);
ULONG d3dc_res_release(d3dc_res *r);

/* The private data of a resource, a surface or a volume. flag 1
 * (D3DSPD_IUNKNOWN) keeps an IUnknown pointer with a reference. */
HRESULT d3dc_priv_set(d3dc_priv **list, const GUID *tag, const void *data, DWORD size,
                      DWORD flags);
HRESULT d3dc_priv_get(d3dc_priv **list, const GUID *tag, void *data, DWORD *size);
HRESULT d3dc_priv_free(d3dc_priv **list, const GUID *tag);
void d3dc_priv_free_all(d3dc_priv **list);

/* ---- Formats (coreres.c) ---- */

/* The uses of a format for d3dc_format_ok. */
#define D3DC_USE_TEXTURE 1
#define D3DC_USE_CUBE 2
#define D3DC_USE_VOLUME 3
#define D3DC_USE_RENDERTARGET 4
#define D3DC_USE_DEPTH 5
#define D3DC_USE_BACKBUFFER 6
#define D3DC_USE_DISPLAY 7

/* Gives 1 when softgfx can use the format for the use. */
int d3dc_format_ok(uint32_t format, int use);
/* Gives the bits of a pixel of the format (4 for DXT1, 8 for the other
 * DXT formats), or 0 for a format that softgfx does not know. */
int d3dc_format_bits(uint32_t format);
/* Gives 1 for a compressed (DXT) format. */
int d3dc_format_dxt(uint32_t format);

/* The display modes: the number of modes of the format, and mode i. */
UINT d3dc_mode_count(uint32_t format);
int d3dc_mode(uint32_t format, UINT i, UINT *w, UINT *h, UINT *rate);
/* Gives the current display mode. */
void d3dc_display_mode(UINT *w, UINT *h, UINT *rate, uint32_t *format);

#endif
