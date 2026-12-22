/* d3d_int.h - the internal objects of softgfx Direct3D.
 *
 * Direct3D draws with softgl. Each device has a softgl context that
 * draws to a 32-bit shadow buffer. The device writes the shadow buffer
 * to its DirectDraw render target at EndScene, and before the program
 * or a blit uses the pixels of the render target.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3D_INT_H
#define SGFX_D3D_INT_H

#define SGFX_D3D_BUILD 1

#include "../ddraw/ddraw_int.h"
#include "../../include/d3d.h"
#include "d3dcore.h"

/* softgl uses the C calling convention on all systems. windows.h sets
 * APIENTRY to __stdcall, so set it to nothing while the GL headers are
 * included. */
#pragma push_macro("APIENTRY")
#pragma push_macro("APIENTRYP")
#undef APIENTRY
#undef APIENTRYP
#define APIENTRY
#define APIENTRYP APIENTRY *
#include <GL/gl.h>
#include <GL/glext.h>
#include <softgl.h>
#undef APIENTRY
#undef APIENTRYP
#pragma pop_macro("APIENTRYP")
#pragma pop_macro("APIENTRY")

typedef struct d3d_object d3d_object;
typedef struct d3d_device d3d_device;
typedef struct d3d_viewport d3d_viewport;
typedef struct d3d_light d3d_light;
typedef struct d3d_material d3d_material;
typedef struct d3d_texture d3d_texture;
typedef struct d3d_exec d3d_exec;
typedef struct d3d_vbuf d3d_vbuf;
typedef struct d3d_vsrc d3d_vsrc;
typedef struct d3d_sblock d3d_sblock;

/* The number of render states: D3DRS_BLENDOPALPHA of Direct3D 9 + 1.
 * DirectX 7 uses the first 153; Direct3D 8 and 9 (d3dcore.h) use the
 * others. */
#define D3D_NUM_RS 210
/* The render states that DirectX 5 to 7 accept. */
#define D3D_NUM_RS7 153
/* The number of light states (D3DLIGHTSTATE_COLORVERTEX + 1). */
#define D3D_NUM_LS 9
/* The number of texture stages, and of their states (D3DTSS_CONSTANT
 * of Direct3D 9 + 1). DirectX 7 uses the first 25. */
#define D3D_NUM_STAGES 8
#define D3D_NUM_TSS 34
/* The texture stage states that DirectX 6 and 7 accept. */
#define D3D_NUM_TSS7 25
/* The number of texture stages that softgl can do at one time (its
 * texture units). */
#define D3D_GL_STAGES 8
/* The number of lights that a viewport can use at one time. */
#define D3D_MAX_LIGHTS 8
/* The number of user clip planes (DirectX 7). */
#define D3D_MAX_CLIP 6
/* The number of transform states (D3DTRANSFORMSTATE_TEXTURE7 + 1). */
#define D3D_NUM_XF 24
/* The largest light index of DirectX 7 plus 1. */
#define D3D_MAX_LIGHT7 4096
/* The largest texture that softgl accepts. */
#define D3D_MAX_TEX 1024

/* The states, operations and values of Direct3D 8 and 9 that d3dtypes.h
 * does not have. The numbers are the numbers of d3d8types.h and
 * d3d9types.h. */
#define SGFX_RS_POINTSIZE 154
#define SGFX_RS_POINTSIZE_MIN 155
#define SGFX_RS_POINTSPRITEENABLE 156
#define SGFX_RS_POINTSCALEENABLE 157
#define SGFX_RS_POINTSCALE_A 158
#define SGFX_RS_MULTISAMPLEANTIALIAS 161
#define SGFX_RS_MULTISAMPLEMASK 162
#define SGFX_RS_PATCHSEGMENTS 164
#define SGFX_RS_POINTSIZE_MAX 166
#define SGFX_RS_COLORWRITEENABLE 168
#define SGFX_RS_BLENDOP 171
#define SGFX_RS_POSITIONORDER 172
#define SGFX_RS_NORMALORDER 173
#define SGFX_RS_SCISSORTESTENABLE 174
#define SGFX_RS_SLOPESCALEDEPTHBIAS 175
#define SGFX_RS_MINTESSELLATIONLEVEL 178
#define SGFX_RS_MAXTESSELLATIONLEVEL 179
#define SGFX_RS_TWOSIDEDSTENCILMODE 185
#define SGFX_RS_CCW_STENCILFAIL 186
#define SGFX_RS_CCW_STENCILZFAIL 187
#define SGFX_RS_CCW_STENCILPASS 188
#define SGFX_RS_CCW_STENCILFUNC 189
#define SGFX_RS_COLORWRITEENABLE1 190
#define SGFX_RS_BLENDFACTOR 193
#define SGFX_RS_SRGBWRITEENABLE 194
#define SGFX_RS_DEPTHBIAS 195
#define SGFX_RS_SEPARATEALPHABLENDENABLE 206
#define SGFX_RS_SRCBLENDALPHA 207
#define SGFX_RS_DESTBLENDALPHA 208
#define SGFX_RS_BLENDOPALPHA 209
#define SGFX_TSS_ADDRESSW 25
#define SGFX_TSS_COLORARG0 26
#define SGFX_TSS_ALPHAARG0 27
#define SGFX_TSS_RESULTARG 28
#define SGFX_TSS_CONSTANT 32
#define SGFX_TSS_SRGB 33 /* D3DSAMP_SRGBTEXTURE */
#define SGFX_TA_CONSTANT 6
#define SGFX_TOP_MULTIPLYADD 25
#define SGFX_TOP_LERP 26
#define SGFX_TADDRESS_MIRRORONCE 5
#define SGFX_BLEND_BLENDFACTOR 14
#define SGFX_BLEND_INVBLENDFACTOR 15
#define SGFX_BLENDOP_ADD 1
#define SGFX_BLENDOP_SUBTRACT 2
#define SGFX_BLENDOP_REVSUBTRACT 3
#define SGFX_BLENDOP_MIN 4
#define SGFX_BLENDOP_MAX 5

/* The IDirect3D2 object of a DirectDraw object. */
struct d3d_object {
  IDirect3D2 iface;
  IDirect3D iface1;  /* the interface of DirectX 3 */
  IDirect3D3 iface3; /* the interface of DirectX 6 */
  IDirect3D7 iface7; /* the interface of DirectX 7 */
  ULONG ref;
  dd_object *dd; /* the DirectDraw object (one reference) */
};

/* A light of DirectX 7: an entry of the light array of a device. */
typedef struct d3d_light7 {
  D3DLIGHT7 l;
  int set; /* SetLight or LightEnable made the light */
  int on;  /* LightEnable turned the light on */
} d3d_light7;

/* The values of one light, for the lights of DirectX 5 and 7. The
 * position and the direction are in world space. */
typedef struct d3d_lightinfo {
  DWORD type; /* D3DLIGHT_POINT, D3DLIGHT_SPOT or D3DLIGHT_DIRECTIONAL */
  float diffuse[3], specular[3], ambient[3];
  float pos[3], dir[3];
  float range, falloff, att[3], theta, phi;
} d3d_lightinfo;

/* The render targets 1 to 3 of Direct3D 9 (D3D_EXTRA_RTS). */
#define D3D_EXTRA_RTS 3

/* An extra render target of a device and its 32-bit shadow buffer,
 * which has the size of the shadow buffer of the device. */
typedef struct d3d_extra_rt {
  dd_surface *s;         /* the surface (one reference), or NULL */
  uint32_t *shadow;      /* the pixels that softgl draws: 0xAARRGGBB */
  size_t size;           /* the pixels of shadow */
  unsigned long serial;  /* the serial of s when the shadow agreed */
  int loaded;            /* the shadow has the pixels of s */
  int in_gl;             /* softgl draws into the shadow */
} d3d_extra_rt;

/* A device: IDirect3DDevice2. */
struct d3d_device {
  IDirect3DDevice2 iface;
  IDirect3DDevice iface1; /* the interface of DirectX 3 */
  IDirect3DDevice3 iface3; /* the interface of DirectX 6 */
  IDirect3DDevice7 iface7; /* the interface of DirectX 7 */
  ULONG ref;
  d3d_object *d3d;   /* one reference */
  dd_surface *rt;    /* the render target (one reference) */
  sgl_context *gl;   /* the softgl context */
  uint32_t *shadow;  /* the pixels that softgl draws: 0xAARRGGBB */
  int sw, sh;        /* the size of the shadow buffer */
  void *gl_depth;    /* the depth_mem of the Z-buffer that softgl uses, or NULL */
  unsigned long rt_serial; /* the serial of rt when the shadow agreed */
  int loaded;        /* the shadow has the pixels of rt */
  int dirty;         /* the shadow has pixels that rt does not have */
  d3d_extra_rt mrt[D3D_EXTRA_RTS]; /* Direct3D 9: render targets 1 to 3 */
  int in_scene;
  d3d_viewport *vps; /* the viewports of the device */
  d3d_viewport *cur; /* the current viewport, or NULL */
  DWORD rs[D3D_NUM_RS];
  DWORD ls[D3D_NUM_LS];
  D3DMATRIX world, view, proj;
  D3DMATRIX worldn[3]; /* WORLD1 to WORLD3: the matrices of vertex blending */
  D3DMATRIX texm[D3D_NUM_STAGES]; /* the texture transforms */
  /* Begin, BeginIndexed, Vertex, Index and End. */
  int in_begin, begin_indexed;
  D3DPRIMITIVETYPE begin_pt;
  DWORD begin_fvf;    /* the vertex format of Begin */
  DWORD begin_stride; /* the size of one vertex of Begin */
  DWORD begin_flags;
  BYTE *begin_verts;  /* the vertices of Begin */
  const BYTE *begin_ext; /* the vertices of BeginIndexed */
  DWORD begin_nverts, begin_cap;
  WORD *begin_idx;
  DWORD begin_nidx, begin_idxcap;
  D3DSTATS stats;
  D3DCLIPSTATUS clip;
  /* The matrix handles of DirectX 3: handle h is entry h - 1. */
  D3DMATRIX *mats;
  BYTE *mat_used;
  DWORD nmats;
  D3DMATRIXHANDLE xform_handle[4]; /* the handle of each transform state */
  /* The vertices that D3DOP_PROCESSVERTICES made. */
  D3DTLVERTEX *tlv;
  DWORD ntlv;
  /* The texture stages of DirectX 6. Until the program uses them
   * (stage_mode is 0), the device uses the texture render states of
   * DirectX 5. */
  int stage_mode;
  DWORD tss[D3D_NUM_STAGES][D3D_NUM_TSS];
  d3d_texture *stage_tex[D3D_NUM_STAGES]; /* one reference each */
  /* The textures of Direct3D 8 and 9 (d3dcore.h), one reference each.
   * A stage uses stage_x when it is not NULL, else stage_tex. */
  d3dc_res *stage_x[D3D_NUM_STAGES];
  /* The scissor rectangle of Direct3D 9 (left, top, right, bottom). */
  long scissor[4];
  /* DirectX 7: the device keeps the viewport, the material and the
   * lights. dx7 is 1 for a device of IDirect3D7. */
  int dx7;
  GUID guid7; /* the device type of CreateDevice */
  D3DVIEWPORT7 vp7;
  D3DMATERIAL7 mat7;
  d3d_light7 *lights7; /* light i is entry i */
  DWORD nlights7;      /* the number of entries */
  float clip_plane[D3D_MAX_CLIP][4];
  /* The state blocks: handle h is entry h - 1. */
  d3d_sblock **sblocks;
  DWORD nsblocks;
  d3d_sblock *rec; /* the block of BeginStateBlock, or NULL */
  /* The functions of the state of a newer interface in a state block
   * (d3dcore.h), or NULL. */
  const d3dc_sb_ext *sb_ext;
  void *sb_user;
  /* The shaders of Direct3D 8 and 9 (d3dcore.h) of the next draws, or
   * NULL for the fixed function, and their constants (4 floats each). */
  d3dc_shader *vs, *ps;
  const float *vsc, *psc;
  UINT nvsc, npsc;
  const int *vsi, *vsb, *psi, *psb; /* the integer and boolean constants, or NULL */
  int glsl_on;                      /* 1 while a GLSL program draws */
  /* d3dc_set_unit_texture: the units (bit u) that read unit_x[u] with
   * the states unit_tss[u] in the next draw. */
  unsigned unit_over;
  d3dc_res *unit_x[D3D_GL_STAGES];
  DWORD unit_tss[D3D_GL_STAGES][D3D_NUM_TSS];
};

/* The state of a newer interface in a state block (d3dcore.h). */
typedef d3dc_sb_ext d3d_sb_ext;

/* A viewport: IDirect3DViewport2. */
struct d3d_viewport {
  IDirect3DViewport2 iface;
  IDirect3DViewport iface1; /* the interface of DirectX 3 */
  IDirect3DViewport3 iface3; /* the interface of DirectX 6 */
  ULONG ref;
  d3d_device *dev;      /* the device of AddViewport, or NULL */
  d3d_viewport *next;   /* the next viewport of dev */
  int set;              /* SetViewport or SetViewport2 was called */
  D3DVIEWPORT2 vp;
  D3DMATERIALHANDLE bg; /* the background material */
  d3d_light *lights;    /* the lights of the viewport */
};

/* A light: IDirect3DLight. */
struct d3d_light {
  IDirect3DLight iface;
  ULONG ref;
  D3DLIGHT2 l;
  d3d_viewport *vp; /* the viewport of AddLight, or NULL */
  d3d_light *next;  /* the next light of vp */
};

/* A material: IDirect3DMaterial2. */
struct d3d_material {
  IDirect3DMaterial2 iface;
  IDirect3DMaterial iface1; /* the interface of DirectX 3 */
  IDirect3DMaterial3 iface3; /* the interface of DirectX 6 */
  ULONG ref;
  D3DMATERIAL m;
  D3DMATERIALHANDLE handle; /* 0 until GetHandle */
};

/* The texture of a surface: IDirect3DTexture2. The surface owns it
 * (dd_surface ext). Its references are the references of the
 * surface. */
struct d3d_texture {
  IDirect3DTexture2 iface;
  IDirect3DTexture iface1; /* the interface of DirectX 3 */
  dd_surface *surf;
  D3DTEXTUREHANDLE handle; /* 0 until GetHandle */
  GLuint name;             /* the softgl texture, or 0 */
  int uploaded;            /* name has the pixels of serial */
  unsigned long serial;
  int keyed;               /* the upload made the color key transparent */
};

/* An execute buffer: IDirect3DExecuteBuffer. */
struct d3d_exec {
  IDirect3DExecuteBuffer iface;
  ULONG ref;
  d3d_device *dev; /* one reference */
  BYTE *data;
  DWORD size;
  int locked;
  D3DEXECUTEDATA ed;
};

/* A vertex buffer: IDirect3DVertexBuffer. */
struct d3d_vbuf {
  IDirect3DVertexBuffer iface;
  IDirect3DVertexBuffer7 iface7; /* the interface of DirectX 7 */
  ULONG ref;
  DWORD caps, fvf, count;
  DWORD stride;  /* the size of one vertex */
  BYTE *data;
  int locked;    /* the number of locks */
  int optimized; /* Optimize was called: the buffer cannot be locked */
};

/* The vertices of a draw: the address and the stride of each value. A
 * value that the vertices do not have has the address NULL. */
struct d3d_vsrc {
  DWORD fvf;
  DWORD count;   /* the number of vertices */
  int rhw;       /* the position is a screen position (D3DFVF_XYZRHW) */
  int ntex;      /* the number of sets of texture coordinates */
  const BYTE *pos, *normal, *diffuse, *specular;
  DWORD pos_stride, normal_stride, diffuse_stride, specular_stride;
  int nblend; /* the number of blend weights */
  const BYTE *blend; /* the blend weights (after the position in an FVF) */
  DWORD blend_stride;
  const BYTE *tex[D3DDP_MAXTEXCOORD];
  DWORD tex_stride[D3DDP_MAXTEXCOORD];
  int tex_dim[D3DDP_MAXTEXCOORD]; /* the number of values of each set */
  /* With a vertex shader: the values of the input registers. */
  const d3dc_elem *in;
  int nin;
};

/* The vtables of DirectX 5. The thunks of the newer interfaces call
 * their methods. */
extern const IDirect3D2Vtbl d3d_obj2_vtbl;
extern const IDirect3DDevice2Vtbl d3d_dev2_vtbl;
extern const IDirect3DViewport2Vtbl d3d_vp2_vtbl;
extern const IDirect3DMaterial2Vtbl d3d_mat2_vtbl;
/* The vtables of DirectX 6 (dx6.c). */
extern const IDirect3D3Vtbl d3d_obj3_vtbl;
extern const IDirect3DDevice3Vtbl d3d_dev3_vtbl;
extern const IDirect3DViewport3Vtbl d3d_vp3_vtbl;
extern const IDirect3DMaterial3Vtbl d3d_mat3_vtbl;
/* The vtables of DirectX 7 (dx7.c). */
extern const IDirect3D7Vtbl d3d_obj7_vtbl;
extern const IDirect3DDevice7Vtbl d3d_dev7_vtbl;

/* Makes the root softgl context if necessary, and gives it. All the
 * device contexts share its textures. Gives NULL on failure. */
sgl_context *d3d_gl_root(void);
/* Gives the GL type for 0xAARRGGBB values in memory with GL_BGRA. On a
 * little-endian processor it is GL_UNSIGNED_BYTE, which softgl copies
 * without floats (about 5 times faster than the packed type). */
GLenum d3d_gl_argb_type(void);

/* Makes the Direct3D object of dd. Gives the interface of the version
 * ver: 1 (IDirect3D), 2 (IDirect3D2), 3 (IDirect3D3) or 7
 * (IDirect3D7). Gives DD_OK on
 * success. */
HRESULT d3d_create(dd_object *dd, int ver, void **ppv);

/* Makes a device of the type guid for the surface s and gives
 * IDirect3DDevice (QueryInterface of a surface in DirectX 3). */
HRESULT d3d_device_query(dd_surface *s, const GUID *guid, void **ppv);

/* Gives 1 when guid is the IID of a device type. */
int d3d_is_device_guid(const GUID *guid);

/* Draws a primitive with the device (DrawIndexedPrimitive when idx is
 * not NULL). */
HRESULT d3d_device_draw(d3d_device *dev, D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt, const BYTE *verts,
                        DWORD nverts, const WORD *idx, DWORD nidx, DWORD flags);

/* Draws a primitive of the vertices src (DrawIndexedPrimitive when idx
 * is not NULL). */
HRESULT d3d_device_draw_src(d3d_device *dev, D3DPRIMITIVETYPE pt, const d3d_vsrc *src,
                            const WORD *idx, DWORD nidx, DWORD flags);

/* d3d_device_draw_src with indices of isize bytes (2 or 4). */
HRESULT d3d_device_draw_ix(d3d_device *dev, D3DPRIMITIVETYPE pt, const d3d_vsrc *src,
                           const void *idx, int isize, DWORD nidx, DWORD flags);

/* The functions of the textures of Direct3D 8 and 9 (core.c). */

/* Binds the texture t in the current texture unit and sends its pixels
 * to softgl when they changed. Gives the GL target (GL_TEXTURE_2D,
 * GL_TEXTURE_CUBE_MAP or GL_TEXTURE_3D) and sets *levels to the number
 * of mipmap levels. */
GLenum d3dc_res_bind(d3dc_res *t, int srgb, int *levels);
/* Adds and removes a reference of the texture t, when t is not NULL. */
void d3dc_res_ref(d3dc_res *t, int add);

/* Gives the size of one vertex of the format fvf, or 0 when the format
 * is not correct. */
DWORD d3d_fvf_size(DWORD fvf);

/* Gives the FVF code of a vertex type of DirectX 5, or 0. */
DWORD d3d_fvf_of_type(D3DVERTEXTYPE vt);

/* Fills src for count vertices of the format fvf at data, one after
 * the other. Gives D3DERR_INVALIDVERTEXFORMAT when the format is not
 * correct. */
HRESULT d3d_vsrc_fvf(d3d_vsrc *src, DWORD fvf, const void *data, DWORD count);

/* Fills src for count vertices of the format fvf in the arrays of
 * DrawPrimitiveStrided. */
HRESULT d3d_vsrc_strided(d3d_vsrc *src, DWORD fvf, const D3DDRAWPRIMITIVESTRIDEDDATA *d,
                         DWORD count);

/* Begin and BeginIndexed (verts is NULL for Begin) with a vertex
 * format. */
HRESULT d3d_device_begin(d3d_device *dev, D3DPRIMITIVETYPE pt, DWORD fvf, const void *verts,
                         DWORD n, DWORD flags);

/* Vertex, Index and End. */
HRESULT d3d_device_vertex(d3d_device *dev, const void *v);
HRESULT d3d_device_index(d3d_device *dev, WORD i);
HRESULT d3d_device_end(d3d_device *dev);

/* Gives the device of an IDirect3DDevice3 pointer of softgfx, or
 * NULL. */
d3d_device *d3d_device_from3(const void FAR *p);

/* Sets the texture of a stage. t can be NULL. */
HRESULT d3d_device_set_texture(d3d_device *dev, DWORD stage, d3d_texture *t);

/* Changes a state of a texture stage. */
HRESULT d3d_device_set_tss(d3d_device *dev, DWORD stage, DWORD t, DWORD v);

/* Gives D3D_OK when softgfx can draw with the texture stages of dev,
 * or the error that tells why not. */
HRESULT d3d_device_validate(d3d_device *dev);

/* Starts to use the texture stages of DirectX 6 (stage_mode). Copies
 * the texture render states to the stages. */
void d3d_device_use_stages(d3d_device *dev);

/* Makes a vertex buffer. Gives IDirect3DVertexBuffer, or
 * IDirect3DVertexBuffer7 when v7 is 1. Gives DD_OK on success. */
HRESULT d3d_vbuf_create(const D3DVERTEXBUFFERDESC *desc, int v7, void **out);

/* Gives the device of an IDirect3DDevice7 pointer of softgfx, or
 * NULL. */
d3d_device *d3d_device_from7(const void FAR *p);

/* Gives the transform matrix of the transform state t, or NULL. */
D3DMATRIX *d3d_device_xform(d3d_device *dev, DWORD t);

/* Fills out with the lights that are on (at most D3D_MAX_LIGHTS).
 * Gives their number. */
int d3d_device_lights(const d3d_device *dev, d3d_lightinfo *out);

/* Fills m with the material of the lights. Gives 0 when the device has
 * no material. */
int d3d_device_material(const d3d_device *dev, D3DMATERIAL7 *m);

/* Gives the ambient light (0xAARRGGBB). */
DWORD d3d_device_ambient(const d3d_device *dev);

/* Gives the viewport of dev for drawing: the current viewport, the
 * viewport of DirectX 7 or the full render target. Gives 0 when the
 * device has no viewport for 3D vertices. */
int d3d_device_viewport(const d3d_device *dev, D3DVIEWPORT2 *vp);

/* Change a render state, a texture stage state or a texture of Direct3D
 * 8 or 9 of dev, or of the state block that dev records (dx7.c). They
 * accept all the states of D3D_NUM_RS and D3D_NUM_TSS. */
HRESULT d3d_device_set_rs_rec(d3d_device *dev, DWORD t, DWORD v);
HRESULT d3d_device_set_tss_rec(d3d_device *dev, DWORD stage, DWORD t, DWORD v);
HRESULT d3d_device_set_xtex(d3d_device *dev, DWORD stage, d3dc_res *t);

/* Sets the extra render target i (0 to D3D_EXTRA_RTS - 1) of dev to the
 * surface s, or removes it (NULL). */
void d3d_device_set_extra_rt(d3d_device *dev, int i, dd_surface *s);

/* Frees the state blocks of dev. */
void d3d_sblock_free_all(d3d_device *dev);

/* Gives the vertex buffer of an interface pointer, or NULL. */
d3d_vbuf *d3d_vbuf_from(const void FAR *p);

/* Transforms (and lights when op has D3DVOP_LIGHT) count vertices of
 * src, from the vertex first, with the transforms and the current
 * viewport of dev. Writes them to dst (the format dst_fvf, which has
 * D3DFVF_XYZRHW), from its vertex dst_first. With D3DPV_DONOTCOPYDATA
 * in flags, the values that op does not make stay as they are. */
HRESULT d3d_process_vertices(d3d_device *dev, const d3d_vsrc *src, DWORD first, DWORD count,
                             DWORD op, BYTE *dst, DWORD dst_fvf, DWORD dst_first, DWORD flags);

/* Changes a render state of dev. */
void d3d_device_set_rs(d3d_device *dev, DWORD t, DWORD v);

/* Gives the matrix of a matrix handle of dev, or NULL. */
D3DMATRIX *d3d_device_matrix(d3d_device *dev, D3DMATRIXHANDLE h);

/* Copies the matrix h to the transform states that use h. */
void d3d_device_matrix_changed(d3d_device *dev, D3DMATRIXHANDLE h);

/* Makes an execute buffer for dev. Gives DD_OK on success. */
HRESULT d3d_exec_create(d3d_device *dev, const D3DEXECUTEBUFFERDESC *desc,
                        LPDIRECT3DEXECUTEBUFFER FAR *out);

/* Gives the execute buffer of an interface pointer, or NULL. */
d3d_exec *d3d_exec_from(const void FAR *p);

/* Runs the instructions of the execute buffer eb with the viewport vp. */
HRESULT d3d_exec_run(d3d_device *dev, d3d_exec *eb, d3d_viewport *vp);

/* Copies the pixels of the texture src to the texture dst. */
HRESULT d3d_texture_load(d3d_texture *dst, d3d_texture *src);

/* Sets out to a * b (row vectors: v * a * b). out can be a or b. */
void d3d_mat_mul(D3DMATRIX *out, const D3DMATRIX *a, const D3DMATRIX *b);

/* Makes a device that draws to the surface rt. Gives DD_OK on
 * success. */
HRESULT d3d_device_create(d3d_object *d3d, const GUID *guid, dd_surface *rt,
                          LPDIRECT3DDEVICE2 FAR *out);

/* Fills the device description of softgfx. hw is 1 for the description
 * of the HAL device and 0 for the RGB device. */
void d3d_device_desc(D3DDEVICEDESC *d, int hw);

/* Makes a viewport, a light or a material. Gives DD_OK on success. */
HRESULT d3d_viewport_create(LPDIRECT3DVIEWPORT2 FAR *out);
HRESULT d3d_light_create(LPDIRECT3DLIGHT FAR *out);
HRESULT d3d_material_create(LPDIRECT3DMATERIAL2 FAR *out);

/* Gives the object of an interface pointer of softgfx, or NULL when p
 * is NULL or is not a softgfx object of that type. */
d3d_viewport *d3d_viewport_from(const void FAR *p);
d3d_light *d3d_light_from(const void FAR *p);
d3d_texture *d3d_texture_from(const void FAR *p);

/* Gives the material of a handle, or NULL. */
d3d_material *d3d_material_get(D3DMATERIALHANDLE h);

/* Gives the texture of a handle, or NULL. */
d3d_texture *d3d_texture_get(D3DTEXTUREHANDLE h);

/* Makes the texture of the surface s if necessary and gives
 * IDirect3DTexture2 (or IDirect3DTexture when v1 is not 0) with one
 * more reference. */
HRESULT d3d_texture_query(dd_surface *s, int v1, void **ppv);

/* Puts the texture t in the handle table at its handle (after
 * SwapTextureHandles). */
void d3d_texture_rehandle(d3d_texture *t);

/* Frees the texture of the surface s. */
void d3d_texture_free(dd_surface *s);

/* Binds the texture t in the current context. Sends the pixels of
 * its surface to softgl when they changed. keyed is 1 when the color
 * key of the surface must be transparent. */
void d3d_texture_bind(d3d_texture *t, int keyed);

/* Removes the viewport vp from its device. */
void d3d_viewport_detach(d3d_viewport *vp);

/* Writes the shadow buffer of dev to its render target, when the shadow
 * has new pixels. present is 1 to show the primary surface after. */
void d3d_device_flush(d3d_device *dev, int present);

/* Makes the context of dev current and makes its shadow buffer agree
 * with the render target. Gives 0 when the device cannot draw. */
int d3d_device_prepare(d3d_device *dev);

/* Clears count rectangles of the current viewport of dev. flags has
 * D3DCLEAR_TARGET and D3DCLEAR_ZBUFFER. color is 0xAARRGGBB. */
HRESULT d3d_device_clear(d3d_device *dev, const D3DVIEWPORT2 *vp, DWORD count, const D3DRECT *rects,
                         DWORD flags, D3DCOLOR color);

/* d3d_device_clear with the depth z and the stencil value stencil
 * (D3DCLEAR_STENCIL). */
HRESULT d3d_device_clear2(d3d_device *dev, const D3DVIEWPORT2 *vp, DWORD count,
                          const D3DRECT *rects, DWORD flags, D3DCOLOR color, D3DVALUE z,
                          DWORD stencil);

/* Gives 1 when the two GUIDs are equal. */
#define d3d_guid_equal(a, b) dd_guid_equal((const GUID *)(a), (const GUID *)(b))

#endif
