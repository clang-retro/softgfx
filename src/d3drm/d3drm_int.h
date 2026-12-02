/* d3drm_int.h - the internal objects of softgfx Direct3D retained mode.
 *
 * Each object of retained mode is a structure. The structure starts
 * with an rm_obj (the common part), and then has one field for each
 * interface of the object (if1, if2, if3 and ifw). The thunks in
 * thunks.c find the structure of an interface pointer, and call the
 * rm_<kind>_<Method> functions of this library.
 *
 * Retained mode draws with the public interfaces of softgfx Direct3D
 * (IDirect3DDevice2 and DrawIndexedPrimitive). It calculates the light
 * itself and gives lit vertices (D3DLVERTEX) to Direct3D.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3DRM_INT_H
#define SGFX_D3DRM_INT_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/d3d.h"
#include "../../include/d3drmwin.h"

#ifndef CLASS_E_CLASSNOTAVAILABLE
#define CLASS_E_CLASSNOTAVAILABLE ((HRESULT)0x80040111L)
#endif

/* The kinds of objects. RM_KIND_OBJ in rm_from accepts all kinds. */
enum {
  RM_KIND_OBJ,
  RM_KIND_D3DRM,
  RM_KIND_DEV,
  RM_KIND_VP,
  RM_KIND_FRAME,
  RM_KIND_MESH,
  RM_KIND_MB,
  RM_KIND_FACE,
  RM_KIND_LIGHT,
  RM_KIND_TEX,
  RM_KIND_WRAP,
  RM_KIND_MAT,
  RM_KIND_ANIM,
  RM_KIND_ASET,
  RM_KIND_UVIS,
  RM_KIND_SHADOW,
  RM_KIND_CLIP,
  RM_KIND_PMESH,
  RM_KIND_IK_VP, /* the interpolators */
  RM_KIND_IK_FRAME,
  RM_KIND_IK_MESH,
  RM_KIND_IK_LIGHT,
  RM_KIND_IK_MAT,
  RM_KIND_IK_TEX,
  RM_KIND_ARRAY
};

typedef struct rm_obj rm_obj;
typedef struct rm_d3drm rm_d3drm;
typedef struct rm_dev rm_dev;
typedef struct rm_vp rm_vp;
typedef struct rm_frame rm_frame;
typedef struct rm_mesh rm_mesh;
typedef struct rm_mb rm_mb;
typedef struct rm_face rm_face;
typedef struct rm_light rm_light;
typedef struct rm_tex rm_tex;
typedef struct rm_wrap rm_wrap;
typedef struct rm_mat rm_mat;
typedef struct rm_anim rm_anim;
typedef struct rm_aset rm_aset;
typedef struct rm_uvis rm_uvis;
typedef struct rm_shadow rm_shadow;
typedef struct rm_clip rm_clip;
typedef struct rm_pmesh rm_pmesh;
typedef struct rm_ik rm_ik;
typedef struct rm_array rm_array;

/* Gives the structure of an interface pointer p: the interface is the
 * field of the structure type. */
#define RM_SELF(p, type, field) ((type *)(void *)((char *)(p) - offsetof(type, field)))

/* A callback and its argument. */
typedef struct rm_cb {
  struct rm_cb *next;
  void (*fn)(void);
  void *arg;
  DWORD order;
} rm_cb;

/* A list of objects. The list holds a reference to each object when the
 * owner says so. */
typedef struct rm_list {
  rm_obj **v;
  int n, cap;
} rm_list;

/* The common part of all objects. */
struct rm_obj {
  int kind;
  ULONG refs;
  void *iface; /* the default interface (the first version) */
  DWORD appdata;
  char *name;
  const char *class_name;
  rm_cb *destroy_cbs;
  rm_d3drm *rm; /* the Direct3DRM object that made this object */
  rm_obj *all_next, *all_prev;
  /* Releases the contents of the object (not the structure). */
  void (*free)(rm_obj *o);
};

/* The Direct3DRM object. */
struct rm_d3drm {
  rm_obj hdr;
  IDirect3DRM if1;
  IDirect3DRM2 if2;
  IDirect3DRM3 if3;
  rm_obj *all; /* all the objects that this object made */
  rm_list devices; /* no references */
  DWORD options;
  char *search;
  DWORD tex_colors, tex_shades;
};

/* A texture copy for a device: a DirectDraw texture surface. */
typedef struct rm_texdev {
  struct rm_texdev *next;
  rm_dev *dev;
  LPDIRECTDRAWSURFACE surf;
  LPDIRECT3DTEXTURE2 tex;
  D3DTEXTUREHANDLE handle;
  unsigned long serial;
} rm_texdev;

/* A device: a DirectDraw surface that Direct3D draws to. */
struct rm_dev {
  rm_obj hdr;
  IDirect3DRMDevice if1;
  IDirect3DRMDevice2 if2;
  IDirect3DRMDevice3 if3;
  IDirect3DRMWinDevice ifw;
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary; /* a device from a clipper: the window */
  LPDIRECTDRAWSURFACE target;  /* the surface that Direct3D draws to */
  LPDIRECTDRAWSURFACE zbuf;    /* the Z-buffer that the device made, or NULL */
  LPDIRECTDRAWCLIPPER clipper;
  LPDIRECT3D2 d3d;
  LPDIRECT3DDEVICE2 d3ddev;
  DWORD w, h;
  D3DRMRENDERQUALITY quality;
  D3DRMTEXTUREQUALITY tex_quality;
  BOOL dither;
  DWORD shades, buffers, render_mode, wire_options;
  DWORD triangles;
  rm_list viewports; /* no references */
  rm_cb *update_cbs;
  int in_scene;
  unsigned long serial; /* changes when the device closes */
};

/* A viewport: a camera frame and a rectangle of a device. */
struct rm_vp {
  rm_obj hdr;
  IDirect3DRMViewport if1;
  IDirect3DRMViewport2 if2;
  rm_dev *dev;       /* a reference */
  rm_frame *camera;  /* a reference */
  LPDIRECT3DVIEWPORT2 ivp;
  LONG x, y;
  DWORD w, h;
  D3DVALUE front, back, field;
  D3DVALUE plane[4]; /* left, right, bottom, top */
  int plane_set;
  D3DRMPROJECTIONTYPE projection;
  BOOL uniform;
  D3DMATRIX view, proj; /* of the last render */
};

/* A frame: a coordinate system in the hierarchy of a scene. */
struct rm_frame {
  rm_obj hdr;
  IDirect3DRMFrame if1;
  IDirect3DRMFrame2 if2;
  IDirect3DRMFrame3 if3;
  rm_frame *parent; /* no reference */
  rm_list children; /* references */
  rm_list visuals;  /* references */
  rm_list lights;   /* references */
  D3DRMMATRIX4D m;  /* the transform to the parent (row vectors) */
  D3DVECTOR vel;    /* the velocity, in the parent */
  D3DVECTOR rot_axis; /* the axis of the rotation, in the parent */
  D3DVALUE rot_theta;
  BOOL vel_rot;
  D3DCOLOR color;
  rm_mat *material; /* a reference, or NULL */
  rm_tex *texture;  /* a reference, or NULL */
  D3DRMMATERIALMODE mat_mode;
  D3DRMMATERIALOVERRIDE override;
  BOOL wrap_u, wrap_v;
  D3DCOLOR bg;
  rm_tex *bg_image; /* a reference, or NULL */
  LPDIRECTDRAWSURFACE bg_depth; /* the depth of the background (a
                                   reference), or NULL */
  BOOL fog_enable;
  D3DRMFOGMODE fog_mode;
  DWORD fog_method;
  D3DCOLOR fog_color;
  D3DVALUE fog_start, fog_end, fog_density;
  D3DRMZBUFFERMODE zmode;
  D3DRMSORTMODE sort;
  BOOL inherit_axes;
  D3DVECTOR axes_dir, axes_up;
  D3DRMBOX box;
  BOOL box_enable;
  DWORD traversal;
  rm_cb *move_cbs;
};

/* A group of a mesh: vertices, faces, and how to draw them. */
typedef struct rm_group {
  D3DRMVERTEX *verts;
  unsigned nverts;
  unsigned *idx; /* the vertices of the faces: count, then the indices */
  unsigned nidx;
  unsigned nfaces, vpf; /* vpf: vertices for each face, or 0 */
  D3DCOLOR color;
  rm_mat *material; /* a reference, or NULL */
  rm_tex *texture;  /* a reference, or NULL */
  D3DRMRENDERQUALITY quality;
  D3DRMMAPPING mapping;
} rm_group;

/* A mesh: groups of faces. */
struct rm_mesh {
  rm_obj hdr;
  IDirect3DRMMesh if1;
  rm_group *groups;
  unsigned ngroups;
};

/* A vertex of a mesh builder. */
typedef struct rm_vertex {
  D3DVECTOR p;
  D3DVALUE u, v;
  D3DCOLOR color;
} rm_vertex;

/* A mesh builder: vertices, normals and faces. */
struct rm_mb {
  rm_obj hdr;
  IDirect3DRMMeshBuilder if1;
  IDirect3DRMMeshBuilder2 if2;
  IDirect3DRMMeshBuilder3 if3;
  rm_vertex *verts;
  int nverts, capverts;
  D3DVECTOR *norms;
  int nnorms, capnorms;
  rm_list faces; /* references to rm_face */
  D3DRMCOLORSOURCE colsrc;
  D3DRMRENDERQUALITY quality;
  BOOL persp;
  DWORD enable;
  rm_list subs;  /* references to the sub-meshes (rm_mb) */
  rm_mb *parent; /* no reference */
};

/* A face: a polygon of a mesh builder, or a face that is not in a mesh
 * builder yet. */
struct rm_face {
  rm_obj hdr;
  IDirect3DRMFace if1;
  IDirect3DRMFace2 if2;
  rm_mb *mb; /* the mesh builder (no reference), or NULL */
  int n, cap;
  int *vi, *ni; /* the vertices and normals in the mesh builder */
  /* A face without a mesh builder keeps its vertices here. */
  D3DVECTOR *pos, *nrm;
  D3DVALUE *uv;
  D3DCOLOR color;
  rm_mat *material; /* a reference, or NULL */
  rm_tex *texture;  /* a reference, or NULL */
  BOOL wrap_u, wrap_v;
};

/* A light. */
struct rm_light {
  rm_obj hdr;
  IDirect3DRMLight if1;
  D3DRMLIGHTTYPE type;
  D3DVALUE r, g, b;
  D3DVALUE att0, att1, att2, range, umbra, penumbra;
  rm_frame *enable_frame; /* no reference */
};

/* A texture: an image in 32-bit ARGB. */
struct rm_tex {
  rm_obj hdr;
  IDirect3DRMTexture if1;
  IDirect3DRMTexture2 if2;
  IDirect3DRMTexture3 if3;
  D3DRMIMAGE image;    /* the image of the program, or a copy */
  int own_image;       /* the library made the buffers of the image */
  uint32_t *argb;
  int w, h;
  int alpha;           /* the image has alpha */
  unsigned long serial;
  rm_texdev *copies;
  DWORD colors, shades, decal_scale;
  BOOL decal_transparency;
  D3DCOLOR decal_color;
  D3DVALUE decal_w, decal_h;
  LONG decal_x, decal_y;
  LONG cache_importance;
  DWORD cache_flags;
  LPDIRECTDRAWSURFACE src_surf; /* a reference, or NULL */
};

/* A wrap: a calculation of texture coordinates. */
struct rm_wrap {
  rm_obj hdr;
  IDirect3DRMWrap if1;
  D3DRMWRAPTYPE type;
  rm_frame *ref; /* a reference, or NULL */
  D3DVECTOR o, d, u;
  D3DVALUE ou, ov, su, sv;
};

/* A material. */
struct rm_mat {
  rm_obj hdr;
  IDirect3DRMMaterial if1;
  IDirect3DRMMaterial2 if2;
  D3DVALUE power;
  D3DVALUE spec[3], emis[3], amb[3];
  int has_amb;
};

/* A key of an animation. */
typedef struct rm_key {
  DWORD type; /* D3DRMANIMATION_ROTATEKEY, SCALEKEY or POSITIONKEY */
  D3DVALUE time;
  DWORD id;
  D3DVALUE v[4]; /* a quaternion (s, x, y, z), or a vector */
} rm_key;

/* An animation: keys that move one frame. */
struct rm_anim {
  rm_obj hdr;
  IDirect3DRMAnimation if1;
  IDirect3DRMAnimation2 if2;
  D3DRMANIMATIONOPTIONS options;
  rm_key *keys; /* in the order of time */
  int nkeys, capkeys;
  DWORD next_id;
  rm_frame *frame; /* a reference, or NULL */
};

/* An animation set: animations that go to the same time. */
struct rm_aset {
  rm_obj hdr;
  IDirect3DRMAnimationSet if1;
  IDirect3DRMAnimationSet2 if2;
  rm_list anims; /* references */
};

/* A user visual: a callback of the program draws it. */
struct rm_uvis {
  rm_obj hdr;
  IDirect3DRMUserVisual if1;
  D3DRMUSERVISUALCALLBACK cb;
  LPVOID arg;
};

/* A shadow: a visual drawn flat on a plane, away from a light. */
struct rm_shadow {
  rm_obj hdr;
  IDirect3DRMShadow if1;
  IDirect3DRMShadow2 if2;
  rm_obj *visual;  /* a reference, or NULL */
  rm_light *light; /* a reference, or NULL */
  D3DVECTOR p, n;  /* a point of the plane and its normal */
  DWORD options;
};

/* A clip plane of a clipped visual. */
/* The largest count of clip planes that apply at one time (render and
 * pick). */
#define RM_MAX_CLIP 32

typedef struct rm_plane {
  DWORD id;
  rm_frame *ref; /* the frame of the plane (a reference), or NULL (the
                    world) */
  D3DVECTOR p, n; /* a point and the normal, in the frame */
} rm_plane;

/* A clipped visual: a visual and planes that cut it. */
struct rm_clip {
  rm_obj hdr;
  IDirect3DRMClippedVisual if1;
  rm_obj *visual; /* a reference, or NULL */
  rm_plane *planes;
  int nplanes, capplanes;
  DWORD next_id;
};

/* The data of a progressive mesh that does not change: its triangles
 * and the order of the edge collapses. Copies of the mesh share it. */
typedef struct rm_pmdata {
  int refs;
  rm_mb *base;     /* the mesh at full detail (a reference) */
  int ntris;
  int *tv;         /* the 3 vertices of each triangle (mesh builder indices) */
  int *tn;         /* the 3 normals of each triangle, or -1 */
  int *tf;         /* the face of each triangle */
  int *parent;     /* the vertex that a vertex goes into */
  int *step;       /* the collapse step of a vertex, or INT_MAX */
  int nsteps;      /* the count of collapses */
  DWORD *nfaces;   /* the triangle count after each count of collapses */
  DWORD nverts;    /* the vertices at full detail */
} rm_pmdata;

/* A progressive mesh: a mesh with a level of detail. */
struct rm_pmesh {
  rm_obj hdr;
  IDirect3DRMProgressiveMesh if1;
  rm_pmdata *data; /* NULL before Load */
  int level;       /* the count of collapses that apply */
  D3DRMRENDERQUALITY quality;
  D3DVALUE min_detail;
  HRESULT load_result;
};

/* A key of an interpolator: the values of one call of a method. */
typedef struct rm_ikey {
  int method;     /* the method (IK_* of ik.c) */
  rm_obj *ref;    /* the reference frame of the method (a reference), or NULL */
  DWORD chain[3]; /* the other arguments that select the key chain */
  D3DVALUE index;
  D3DVALUE *v;    /* the values */
  int nv;
} rm_ikey;

/* The interface field of an interpolator for an object interface. */
typedef struct rm_ikif {
  const void *lpVtbl;
} rm_ikif;

/* An interpolator: keys of the methods of one kind of object. */
struct rm_ik {
  rm_obj hdr;
  IDirect3DRMInterpolator ifi;
  rm_ikif ik1, ik2, ik3; /* the object interfaces that record keys */
  rm_list attached;      /* references */
  rm_ikey *keys;
  int nkeys, capkeys;
  D3DVALUE index;
};

/* The kinds of arrays. */
enum {
  RM_ARR_DEVICE,
  RM_ARR_VIEWPORT,
  RM_ARR_FRAME,
  RM_ARR_VISUAL,
  RM_ARR_LIGHT,
  RM_ARR_FACE,
  RM_ARR_OBJECT,
  RM_ARR_ANIMATION,
  RM_ARR_PICKED, /* IDirect3DRMPickedArray */
  RM_ARR_PICKED2 /* IDirect3DRMPicked2Array */
};

/* A pick: a visual that a ray hits. */
typedef struct rm_pick {
  rm_list path; /* the frames from the root to the frame of the visual
                   (references) */
  D3DVALUE dist; /* the distance on the ray */
  D3DRMPICKDESC2 desc;
} rm_pick;

/* An array of objects (IDirect3DRMFrameArray and the others). */
struct rm_array {
  struct {
    const void *lpVtbl;
  } iface;
  ULONG refs;
  int type;
  rm_list items; /* references */
  rm_pick *picks; /* the picked arrays: one pick for each item */
};

/* An entry of the vtable table of thunks.c. */
typedef struct rm_vtbl_entry {
  const void *vtbl;
  int kind;
  size_t offset;
  const IID *iid;
} rm_vtbl_entry;

extern const rm_vtbl_entry rm_vtbls[];
void rm_set_vtbls(rm_obj *o);

#include "thunks.h"

/* ---- object.c ---- */

/* Allocates an object of a kind, with one reference. The default
 * interface is at the offset iface. Gives NULL when no memory. */
void *rm_obj_new(rm_d3drm *rm, int kind, size_t size, size_t iface, const char *class_name,
                 void (*free_fn)(rm_obj *));
/* Gives the object of an interface pointer of the library, or NULL when
 * the pointer is not one of an object of that kind. */
rm_obj *rm_from(const void *iface, int kind);
/* Adds a reference to an object (NULL is allowed). */
void rm_ref(void *o);
/* Removes a reference from an object (NULL is allowed). */
void rm_unref(void *o);
/* Replaces a reference: *slot gets o. */
void rm_assign(void *slot, void *o);
/* Adds an object to a list. With ref, the list adds a reference. Gives
 * 0, or -1 when no memory. */
int rm_list_add(rm_list *l, void *o, int ref);
/* Gives the index of an object in a list, or -1. */
int rm_list_find(const rm_list *l, const void *o);
/* Removes the object at an index. With ref, the list removes its
 * reference. */
void rm_list_remove(rm_list *l, int i, int ref);
/* Removes all the objects of a list. */
void rm_list_clear(rm_list *l, int ref);
/* Makes an array of a type with the objects of a list. Gives NULL when
 * no memory. */
rm_array *rm_array_new(int type, const rm_list *items);
/* Adds a callback to a list. Gives 0, or -1 when no memory. */
int rm_cb_add(rm_cb **list, void (*fn)(void), void *arg, DWORD order);
/* Removes a callback from a list. Gives 0, or -1 when it is not there. */
int rm_cb_del(rm_cb **list, void (*fn)(void), void *arg);
/* Releases all the callbacks of a list. */
void rm_cb_free(rm_cb **list);
/* Gives the interface of an object for an IID, with a reference.
 * Gives E_NOINTERFACE when the object has no such interface. */
HRESULT rm_query(rm_obj *o, const IID *iid, void **out);
/* Gives 1 when two GUIDs are equal. */
int rm_guid_eq(const GUID *a, const GUID *b);
/* Copies a string into a new buffer. Gives NULL for NULL. */
char *rm_strdup(const char *s);

/* ---- The makers of the objects ---- */

/* Each one makes an object with one reference, or gives NULL when no
 * memory. */
rm_frame *rm_frame_new(rm_d3drm *rm);
rm_mesh *rm_mesh_new(rm_d3drm *rm);
rm_mb *rm_mb_new(rm_d3drm *rm);
rm_face *rm_face_new(rm_d3drm *rm);
rm_light *rm_light_new(rm_d3drm *rm);
rm_tex *rm_tex_new(rm_d3drm *rm);
rm_wrap *rm_wrap_new(rm_d3drm *rm);
rm_mat *rm_mat_new(rm_d3drm *rm);
rm_dev *rm_dev_new(rm_d3drm *rm);
rm_vp *rm_vp_new(rm_d3drm *rm);
/* Make copies of a texture, a viewport and a device (Clone). They give
 * NULL on an error. */
rm_tex *rm_tex_clone(rm_tex *t);
rm_vp *rm_vp_clone(rm_vp *v);
rm_dev *rm_dev_clone(rm_dev *d);
rm_anim *rm_anim_new(rm_d3drm *rm);
rm_aset *rm_aset_new(rm_d3drm *rm);
rm_uvis *rm_uvis_new(rm_d3drm *rm);
rm_shadow *rm_shadow_new(rm_d3drm *rm);
rm_clip *rm_clip_new(rm_d3drm *rm);
rm_pmesh *rm_pmesh_new(rm_d3drm *rm);
/* Makes an interpolator of a kind (RM_KIND_IK_*). */
rm_ik *rm_ik_new(rm_d3drm *rm, int kind);
/* Makes a copy of an interpolator and its keys, without the attached
 * objects. Gives NULL when there is no memory. */
rm_ik *rm_ik_clone(rm_ik *ik);

/* ---- math.c ---- */

/* Sets m to the identity. */
void rm_identity(D3DRMMATRIX4D m);
/* r = a * b (r can be a or b). */
void rm_mul(D3DRMMATRIX4D r, D3DRMMATRIX4D a, D3DRMMATRIX4D b);
/* Inverts an affine transform. */
void rm_inverse(D3DRMMATRIX4D r, D3DRMMATRIX4D m);
/* Transforms a point (row vector) by m. */
D3DVECTOR rm_xform(D3DRMMATRIX4D m, const D3DVECTOR *v);
/* Transforms a direction by the 3x3 part of m. */
D3DVECTOR rm_xdir(D3DRMMATRIX4D m, const D3DVECTOR *v);
/* Sets m to a rotation of theta radians about an axis. */
void rm_rotation(D3DRMMATRIX4D m, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta);
/* Gives a normalized vector, or v when its length is 0. */
D3DVECTOR rm_norm(D3DVECTOR v);
/* Gives the dot product. */
D3DVALUE rm_dot(const D3DVECTOR *a, const D3DVECTOR *b);
/* Gives the cross product. */
D3DVECTOR rm_cross(const D3DVECTOR *a, const D3DVECTOR *b);
/* Gives a vector. */
D3DVECTOR rm_vec(D3DVALUE x, D3DVALUE y, D3DVALUE z);
/* Gives a value from 0 to 255 of a value from 0 to 1. */
unsigned rm_byte(D3DVALUE v);

/* ---- frame.c ---- */

/* Gives the transform from a frame to the world (the root frame). NULL
 * gives the identity. */
void rm_frame_world(rm_frame *f, D3DRMMATRIX4D m);
/* Gives the root of the hierarchy of a frame. */
rm_frame *rm_frame_root(rm_frame *f);

/* ---- mesh.c ---- */

/* Releases the groups of a mesh. */
void rm_mesh_clear(rm_mesh *m);
/* Releases an array of groups. */
void rm_groups_free(rm_group *g, unsigned n);
/* Makes groups of the faces of a mesh builder, one group for each
 * material, texture and wrap. Each vertex of a face is a vertex of the
 * group. With flat, the vertices get the normal of the face. Gives 0, or
 * -1 when no memory. */
int rm_mb_groups(rm_mb *mb, int flat, rm_group **out, unsigned *n);
/* Gives the box of a mesh builder. Gives 0 when it has no vertices. */
int rm_mb_box(rm_mb *mb, D3DRMBOX *box);
/* Adds a face object to a mesh builder (the face is empty, or has
 * indices of this mesh builder). Gives 0, or -1 when no memory. */
int rm_mb_attach(rm_mb *mb, rm_face *f);

/* ---- face.c ---- */

/* Makes room for one more vertex in a face. Gives 0, or -1 when no
 * memory. */
int rm_face_grow(rm_face *f);
/* Gives the position of vertex i of a face. */
D3DVECTOR rm_face_pos(rm_face *f, int i);
/* Gives the normal of a face, or (0, 0, 0). */
D3DVECTOR rm_face_normal(rm_face *f);
/* Gives the normal of vertex i of a face. */
D3DVECTOR rm_face_vnormal(rm_face *f, int i);
/* Makes a face keep its own vertices: its mesh builder goes away. */
void rm_face_detach(rm_face *f);

/* ---- texture.c ---- */

/* Gives the Direct3D texture handle of a texture for a device, or 0. */
D3DTEXTUREHANDLE rm_tex_handle(rm_tex *t, rm_dev *dev);
/* Releases the copies of a texture for a device (all devices: NULL). */
void rm_tex_drop(rm_tex *t, rm_dev *dev);
/* Reads a whole file, by its name or from each directory of the search
 * path of rm (rm can be NULL). Gives NULL when it cannot. The caller
 * frees the data. */
unsigned char *rm_read_file(rm_d3drm *rm, const char *name, long *size);

/* ---- clone.c ---- */

/* Makes a copy of an object with one reference. Gives E_NOTIMPL for a
 * kind of object that has no copies. */
HRESULT rm_clone(rm_obj *o, rm_obj **out);

/* ---- pmesh.c ---- */

/* Makes groups of the triangles of a progressive mesh at its level of
 * detail. Gives 0, or -1 when no memory or no data. */
int rm_pmesh_groups(rm_pmesh *pm, rm_group **out, unsigned *n);

/* ---- pick.c ---- */

/* Gives the visuals of a frame hierarchy that a ray in world space
 * hits, nearest first, in a picked array of a type (RM_ARR_PICKED or
 * RM_ARR_PICKED2). The direction has length 1. */
HRESULT rm_pick_ray(rm_frame *root, D3DVECTOR org, D3DVECTOR dir, DWORD flags, int type,
                    rm_array **out);

/* ---- deflate.c ---- */

/* A buffer of bytes that grows. */
typedef struct rm_buf {
  unsigned char *d;
  size_t n, cap;
} rm_buf;

/* Adds bytes to a buffer. Gives 0, or -1 when no memory. */
int rm_buf_add(rm_buf *b, const void *d, size_t n);
/* Decodes deflate data (RFC 1951) and adds the bytes to out. A match can
 * use the bytes that are already in out. Gives 0, or -1 when the data
 * is not correct or there is no memory. */
int rm_inflate(const unsigned char *src, size_t n, rm_buf *out);
/* Encodes bytes as deflate data and adds it to out. Gives 0, or -1 when
 * no memory. */
int rm_deflate(const unsigned char *src, size_t n, rm_buf *out);

/* ---- xfile.c, xload.c, xsave.c: DirectX files ---- */

/* A node of a DirectX file: a data object, or a reference to one. */
typedef struct rm_xnode rm_xnode;
struct rm_xnode {
  char *type; /* the name of the template; NULL for a reference */
  char *name; /* the name of the object, or NULL */
  GUID guid;
  int has_guid;
  double *num; /* all the numbers of the data, in order */
  unsigned nnum, capnum;
  char **str; /* all the strings of the data, in order */
  unsigned nstr;
  rm_xnode **kids; /* the child objects and the references */
  unsigned nkids, capkids;
  rm_xnode *target; /* of a reference: its object, or NULL */
};

/* Reads a DirectX file in memory (the text or the binary format). The
 * children of *root are the top level data objects. */
HRESULT rm_x_parse(const unsigned char *d, long n, rm_xnode **root);
/* Frees a node and its children. */
void rm_x_free(rm_xnode *n);
/* Gives the data object of a node: the object of a reference, or the
 * node itself. */
rm_xnode *rm_x_deref(rm_xnode *n);

/* ---- viewport.c ---- */

/* Gives the view and projection transforms of a viewport. */
void rm_vp_matrices(rm_vp *v, D3DRMMATRIX4D view, D3DRMMATRIX4D proj);

/* ---- render.c ---- */

/* Draws a frame hierarchy in a viewport. */
HRESULT rm_render(rm_vp *vp, rm_frame *scene);
/* Releases the copies of the textures for a device. */
void rm_dev_drop_textures(rm_dev *dev);

#endif
