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

/* The number of render states (D3DRENDERSTATE_STIPPLEPATTERN31 + 1). */
#define D3D_NUM_RS 96
/* The number of light states (D3DLIGHTSTATE_FOGDENSITY + 1). */
#define D3D_NUM_LS 8
/* The number of lights that a viewport can use at one time. */
#define D3D_MAX_LIGHTS 8
/* The largest texture that softgl accepts. */
#define D3D_MAX_TEX 1024

/* The IDirect3D2 object of a DirectDraw object. */
struct d3d_object {
  IDirect3D2 iface;
  IDirect3D iface1;  /* the interface of DirectX 3 */
  ULONG ref;
  dd_object *dd; /* the DirectDraw object (one reference) */
};

/* A device: IDirect3DDevice2. */
struct d3d_device {
  IDirect3DDevice2 iface;
  IDirect3DDevice iface1; /* the interface of DirectX 3 */
  ULONG ref;
  d3d_object *d3d;   /* one reference */
  dd_surface *rt;    /* the render target (one reference) */
  sgl_context *gl;   /* the softgl context */
  uint32_t *shadow;  /* the pixels that softgl draws: 0xAARRGGBB */
  int sw, sh;        /* the size of the shadow buffer */
  unsigned long rt_serial; /* the serial of rt when the shadow agreed */
  int loaded;        /* the shadow has the pixels of rt */
  int dirty;         /* the shadow has pixels that rt does not have */
  int in_scene;
  d3d_viewport *vps; /* the viewports of the device */
  d3d_viewport *cur; /* the current viewport, or NULL */
  DWORD rs[D3D_NUM_RS];
  DWORD ls[D3D_NUM_LS];
  D3DMATRIX world, view, proj;
  /* Begin, BeginIndexed, Vertex, Index and End. */
  int in_begin, begin_indexed;
  D3DPRIMITIVETYPE begin_pt;
  D3DVERTEXTYPE begin_vt;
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
};

/* A viewport: IDirect3DViewport2. */
struct d3d_viewport {
  IDirect3DViewport2 iface;
  IDirect3DViewport iface1; /* the interface of DirectX 3 */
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

/* Makes the root softgl context if necessary, and gives it. All the
 * device contexts share its textures. Gives NULL on failure. */
sgl_context *d3d_gl_root(void);

/* Makes the Direct3D object of dd. Gives IDirect3D2, or IDirect3D when
 * v1 is not 0. Gives DD_OK on success. */
HRESULT d3d_create(dd_object *dd, int v1, void **ppv);

/* Makes a device of the type guid for the surface s and gives
 * IDirect3DDevice (QueryInterface of a surface in DirectX 3). */
HRESULT d3d_device_query(dd_surface *s, const GUID *guid, void **ppv);

/* Gives 1 when guid is the IID of a device type. */
int d3d_is_device_guid(const GUID *guid);

/* Draws a primitive with the device (DrawIndexedPrimitive when idx is
 * not NULL). */
HRESULT d3d_device_draw(d3d_device *dev, D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt, const BYTE *verts,
                        DWORD nverts, const WORD *idx, DWORD nidx, DWORD flags);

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

/* Gives 1 when the two GUIDs are equal. */
#define d3d_guid_equal(a, b) dd_guid_equal((const GUID *)(a), (const GUID *)(b))

#endif
