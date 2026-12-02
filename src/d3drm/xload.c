/* xload.c - the Load methods of Direct3D retained mode: mesh builders
 * and frames from DirectX files (.x).
 *
 * The loaders know these standard templates: Mesh, MeshNormals,
 * MeshTextureCoords, MeshVertexColors, MeshMaterialList, Material,
 * TextureFilename, Frame, FrameTransformMatrix, AnimationSet, Animation,
 * AnimationKey and AnimationOptions. They ignore the other data
 * objects.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* The maximum depth of frames in a file. */
#define MAX_FRAMES 64

/* An object that the load made from a data object. */
typedef struct xmade {
  rm_xnode *node;
  rm_obj *obj; /* a reference */
} xmade;

/* A texture that the load made from a file name. */
typedef struct xtex {
  char *name;
  rm_tex *tex; /* a reference, or NULL when the file is not found */
} xtex;

/* The state of one load. */
typedef struct xload {
  rm_d3drm *rm;
  D3DRMLOADOPTIONS opt;
  D3DRMLOADTEXTURECALLBACK tcb;
  D3DRMLOADTEXTURE3CALLBACK tcb3;
  LPVOID targ;
  char dir[512]; /* the folder of the file, with a '/' at the end */
  xmade *made;
  unsigned nmade, capmade;
  xtex *texs;
  unsigned ntexs;
} xload;

/* Gives number i of a data object, or 0 when it has no number i. */
static double num(const rm_xnode *n, unsigned i) {
  return i < n->nnum ? n->num[i] : 0.0;
}

/* Gives number i of a data object as a count, or -1 when it is not a
 * count that can be correct. */
static long count(const rm_xnode *n, unsigned i) {
  double v = num(n, i);
  if (v < 0.0 || v > 16777216.0 || i >= n->nnum)
    return -1;
  return (long)v;
}

/* Gives 1 when a data object has the template name t. */
static int is(const rm_xnode *n, const char *t) {
  return n && n->type && strcmp(n->type, t) == 0;
}

/* Releases the objects of a load. */
static void load_end(xload *l) {
  unsigned i;
  for (i = 0; i < l->nmade; i++)
    rm_unref(l->made[i].obj);
  for (i = 0; i < l->ntexs; i++) {
    rm_unref(l->texs[i].tex);
    free(l->texs[i].name);
  }
  free(l->made);
  free(l->texs);
}

/* Gives the object made from a data object, or NULL. */
static rm_obj *made(xload *l, const rm_xnode *n) {
  unsigned i;
  for (i = 0; i < l->nmade; i++)
    if (l->made[i].node == n)
      return l->made[i].obj;
  return NULL;
}

/* Keeps an object made from a data object (it adds a reference). Gives
 * 0, or -1 when no memory. */
static int keep(xload *l, rm_xnode *n, rm_obj *o) {
  if (l->nmade == l->capmade) {
    unsigned cap = l->capmade ? l->capmade * 2 : 16;
    xmade *v = (xmade *)realloc(l->made, cap * sizeof(*v));
    if (!v)
      return -1;
    l->made = v;
    l->capmade = cap;
  }
  rm_ref(o);
  l->made[l->nmade].node = n;
  l->made[l->nmade].obj = o;
  l->nmade++;
  return 0;
}

/* Gives a texture from the texture callback of the program, or NULL. */
static rm_tex *callback_texture(xload *l, char *name) {
  rm_tex *t = NULL;
  if (l->tcb3) {
    LPDIRECT3DRMTEXTURE3 p = NULL;
    if (l->tcb3(name, l->targ, &p) == D3DRM_OK && p) {
      t = (rm_tex *)rm_from(p, RM_KIND_TEX);
      if (!t)
        p->lpVtbl->Release(p);
    }
  } else if (l->tcb) {
    LPDIRECT3DRMTEXTURE p = NULL;
    if (l->tcb(name, l->targ, &p) == D3DRM_OK && p) {
      t = (rm_tex *)rm_from(p, RM_KIND_TEX);
      if (!t)
        p->lpVtbl->Release(p);
    }
  }
  return t;
}

/* Gives a texture from a file, by its name or in the folder of the
 * DirectX file. Gives NULL when the file is not found. */
static rm_tex *file_texture(xload *l, const char *name) {
  rm_tex *t = rm_tex_new(l->rm);
  if (!t)
    return NULL;
  if (rm_tex_InitFromFile(t, name) != D3DRM_OK) {
    char path[512];
    if (!l->dir[0] || strlen(l->dir) + strlen(name) + 1 > sizeof(path)) {
      rm_unref(t);
      return NULL;
    }
    strcpy(path, l->dir);
    strcat(path, name);
    if (rm_tex_InitFromFile(t, path) != D3DRM_OK) {
      rm_unref(t);
      return NULL;
    }
  }
  return t;
}

/* Gives the texture of a file name (no reference), or NULL. The load
 * makes each texture one time. */
static rm_tex *texture(xload *l, const char *name) {
  xtex *v;
  char *copy;
  rm_tex *t;
  unsigned i;
  for (i = 0; i < l->ntexs; i++)
    if (strcmp(l->texs[i].name, name) == 0)
      return l->texs[i].tex;
  copy = rm_strdup(name);
  v = (xtex *)realloc(l->texs, (l->ntexs + 1) * sizeof(*v));
  if (!copy || !v) {
    free(copy);
    if (v)
      l->texs = v;
    return NULL;
  }
  l->texs = v;
  t = callback_texture(l, copy);
  if (!t)
    t = file_texture(l, copy);
  if (t && !t->hdr.name)
    rm_obj_SetName(&t->hdr, copy);
  v[l->ntexs].name = copy;
  v[l->ntexs].tex = t;
  l->ntexs++;
  return t;
}

/* Gives the material of a Material data object (no reference), and its
 * face color and its texture. Gives NULL when no memory. */
static rm_mat *material(xload *l, rm_xnode *n, D3DCOLOR *color, rm_tex **tex) {
  rm_mat *m = (rm_mat *)made(l, n);
  unsigned i;
  *color = D3DRMCreateColorRGBA((D3DVALUE)num(n, 0), (D3DVALUE)num(n, 1), (D3DVALUE)num(n, 2),
                                (D3DVALUE)(n->nnum > 3 ? num(n, 3) : 1.0));
  *tex = NULL;
  for (i = 0; i < n->nkids; i++) {
    rm_xnode *k = rm_x_deref(n->kids[i]);
    if (is(k, "TextureFilename") && k->nstr > 0)
      *tex = texture(l, k->str[0]);
  }
  if (m)
    return m;
  m = rm_mat_new(l->rm);
  if (!m)
    return NULL;
  m->power = (D3DVALUE)num(n, 4);
  for (i = 0; i < 3; i++) {
    m->spec[i] = (D3DVALUE)num(n, 5 + i);
    m->emis[i] = (D3DVALUE)num(n, 8 + i);
  }
  if (n->name)
    rm_obj_SetName(&m->hdr, n->name);
  if (keep(l, n, &m->hdr)) {
    rm_unref(m);
    return NULL;
  }
  rm_unref(m);
  return m;
}

/* Reads a MeshNormals data object into the faces from face f0. */
static HRESULT mesh_normals(rm_mb *mb, rm_xnode *k, int f0, long nf) {
  long nn = count(k, 0), nfn, f;
  unsigned p;
  int n0 = mb->nnorms;
  if (nn < 0 || (unsigned long)nn * 3 + 1 > k->nnum)
    return D3DRMERR_BADFILE;
  for (f = 0; f < nn; f++)
    if (rm_mb_AddNormal(mb, (D3DVALUE)num(k, 1 + 3 * f), (D3DVALUE)num(k, 2 + 3 * f),
                        (D3DVALUE)num(k, 3 + 3 * f)) < 0)
      return D3DRMERR_BADALLOC;
  p = (unsigned)(1 + 3 * nn);
  nfn = count(k, p++);
  for (f = 0; f < nfn && f < nf; f++) {
    rm_face *face = (rm_face *)mb->faces.v[f0 + f];
    long c = count(k, p++), j;
    if (c < 0)
      return D3DRMERR_BADFILE;
    for (j = 0; j < c; j++) {
      long i = count(k, p++);
      if (i < 0)
        return D3DRMERR_BADFILE;
      if (j < face->n && i < nn)
        face->ni[j] = n0 + (int)i;
    }
  }
  return D3DRM_OK;
}

/* Reads a MeshMaterialList data object into the faces from face f0. */
static HRESULT mesh_materials(xload *l, rm_mb *mb, rm_xnode *k, int f0, long nf) {
  rm_xnode *mats[256];
  unsigned nm = 0, i;
  long ni = count(k, 1), f;
  if (ni < 0)
    return D3DRMERR_BADFILE;
  for (i = 0; i < k->nkids && nm < 256; i++) {
    rm_xnode *m = rm_x_deref(k->kids[i]);
    if (is(m, "Material"))
      mats[nm++] = m;
  }
  if (nm == 0)
    return D3DRM_OK;
  for (f = 0; f < nf; f++) {
    rm_face *face = (rm_face *)mb->faces.v[f0 + f];
    long mi = ni == 0 ? 0 : count(k, 2 + (unsigned)(f < ni ? f : ni - 1));
    D3DCOLOR color;
    rm_tex *tex;
    rm_mat *m;
    if (mi < 0 || (unsigned long)mi >= nm)
      continue;
    m = material(l, mats[mi], &color, &tex);
    if (!m)
      return D3DRMERR_BADALLOC;
    face->color = color;
    rm_assign(&face->material, m);
    rm_assign(&face->texture, tex);
  }
  return D3DRM_OK;
}

/* Adds the vertices, the normals and the faces of a Mesh data object to
 * a mesh builder. */
static HRESULT mesh(xload *l, rm_xnode *n, rm_mb *mb) {
  long nv = count(n, 0), nf, f, i;
  int v0 = mb->nverts, f0 = mb->faces.n;
  unsigned p;
  HRESULT hr;
  if (nv < 0 || (unsigned long)nv * 3 + 2 > n->nnum)
    return D3DRMERR_BADFILE;
  for (i = 0; i < nv; i++)
    if (rm_mb_AddVertex(mb, (D3DVALUE)num(n, 1 + 3 * i), (D3DVALUE)num(n, 2 + 3 * i),
                        (D3DVALUE)num(n, 3 + 3 * i)) < 0)
      return D3DRMERR_BADALLOC;
  p = (unsigned)(1 + 3 * nv);
  nf = count(n, p++);
  if (nf < 0)
    return D3DRMERR_BADFILE;
  for (f = 0; f < nf; f++) {
    long c = count(n, p++), j;
    rm_face *face;
    if (c < 0 || p + (unsigned long)c > n->nnum)
      return D3DRMERR_BADFILE;
    face = rm_face_new(l->rm);
    if (!face || rm_mb_attach(mb, face)) {
      rm_unref(face);
      return D3DRMERR_BADALLOC;
    }
    rm_unref(face);
    for (j = 0; j < c; j++) {
      long v = count(n, p++);
      if (v < 0 || v >= nv)
        return D3DRMERR_BADFILE;
      if (rm_face_grow(face))
        return D3DRMERR_BADALLOC;
      face->vi[face->n] = v0 + (int)v;
      face->ni[face->n] = -1;
      face->n++;
    }
  }
  for (i = 0; i < (long)n->nkids; i++) {
    rm_xnode *k = rm_x_deref(n->kids[i]);
    hr = D3DRM_OK;
    if (is(k, "MeshNormals")) {
      hr = mesh_normals(mb, k, f0, nf);
    } else if (is(k, "MeshTextureCoords")) {
      long nt = count(k, 0), t;
      for (t = 0; t < nt && t < nv; t++) {
        mb->verts[v0 + t].u = (D3DVALUE)num(k, 1 + 2 * (unsigned)t);
        mb->verts[v0 + t].v = (D3DVALUE)num(k, 2 + 2 * (unsigned)t);
      }
    } else if (is(k, "MeshVertexColors")) {
      long nc = count(k, 0), c;
      for (c = 0; c < nc; c++) {
        long v = count(k, 1 + 5 * (unsigned)c);
        unsigned q = 2 + 5 * (unsigned)c;
        if (v >= 0 && v < nv)
          mb->verts[v0 + v].color =
              D3DRMCreateColorRGBA((D3DVALUE)num(k, q), (D3DVALUE)num(k, q + 1),
                                   (D3DVALUE)num(k, q + 2), (D3DVALUE)num(k, q + 3));
      }
      mb->colsrc = D3DRMCOLOR_FROMVERTEX;
    } else if (is(k, "MeshMaterialList")) {
      hr = mesh_materials(l, mb, k, f0, nf);
    }
    if (hr != D3DRM_OK)
      return hr;
  }
  if (n->name && !mb->hdr.name)
    rm_obj_SetName(&mb->hdr, n->name);
  return D3DRM_OK;
}

/* Gives the mesh builder of a Mesh data object, with a reference. The
 * load makes one mesh builder for each data object. */
static HRESULT mesh_builder(xload *l, rm_xnode *n, rm_mb **out) {
  rm_mb *mb = (rm_mb *)made(l, n);
  HRESULT hr;
  if (!mb && n->name && (l->opt & D3DRMLOAD_INSTANCEBYREFERENCE)) {
    rm_obj *o = NULL;
    if (rm_d3drm_GetNamedObject(l->rm, n->name, &o) == D3DRM_OK) {
      if (o->kind == RM_KIND_MB)
        mb = (rm_mb *)o;
      if (mb && keep(l, n, o)) {
        rm_unref(o);
        return D3DRMERR_BADALLOC;
      }
      rm_unref(o);
    }
  }
  if (mb) {
    rm_ref(mb);
    *out = mb;
    return D3DRM_OK;
  }
  mb = rm_mb_new(l->rm);
  if (!mb)
    return D3DRMERR_BADALLOC;
  hr = mesh(l, n, mb);
  if (hr == D3DRM_OK && keep(l, n, &mb->hdr))
    hr = D3DRMERR_BADALLOC;
  if (hr != D3DRM_OK) {
    rm_unref(mb);
    return hr;
  }
  *out = mb;
  return D3DRM_OK;
}

static HRESULT frame(xload *l, rm_xnode *n, rm_frame *f, int depth);

/* Makes a frame of a Frame data object as a child of parent (parent
 * can be NULL). Gives the frame with a reference. */
static HRESULT new_frame(xload *l, rm_xnode *n, rm_frame *parent, int depth, rm_frame **out) {
  rm_frame *c = rm_frame_new(l->rm);
  HRESULT hr;
  if (!c)
    return D3DRMERR_BADALLOC;
  hr = parent ? rm_frame_AddChild(parent, c) : D3DRM_OK;
  if (hr == D3DRM_OK && keep(l, n, &c->hdr))
    hr = D3DRMERR_BADALLOC;
  if (hr == D3DRM_OK)
    hr = frame(l, n, c, depth);
  if (hr != D3DRM_OK) {
    if (parent)
      rm_frame_DeleteChild(parent, c);
    rm_unref(c);
    return hr;
  }
  *out = c;
  return D3DRM_OK;
}

/* Adds a mesh of a Mesh data object to a frame as a visual. */
static HRESULT frame_mesh(xload *l, rm_xnode *n, rm_frame *f) {
  rm_mb *mb = NULL;
  HRESULT hr = mesh_builder(l, n, &mb);
  if (hr != D3DRM_OK)
    return hr;
  hr = rm_frame_AddVisual(f, &mb->hdr);
  rm_unref(mb);
  return hr;
}

/* Reads a Frame data object into a frame: its transform, its meshes
 * and its child frames. */
static HRESULT frame(xload *l, rm_xnode *n, rm_frame *f, int depth) {
  unsigned i;
  if (depth > MAX_FRAMES)
    return D3DRMERR_BADFILE;
  if (n->name && !f->hdr.name)
    rm_obj_SetName(&f->hdr, n->name);
  for (i = 0; i < n->nkids; i++) {
    rm_xnode *k = rm_x_deref(n->kids[i]);
    HRESULT hr = D3DRM_OK;
    if (is(k, "FrameTransformMatrix") && k->nnum >= 16) {
      int r, c;
      for (r = 0; r < 4; r++)
        for (c = 0; c < 4; c++)
          f->m[r][c] = (D3DVALUE)k->num[r * 4 + c];
    } else if (is(k, "Frame")) {
      rm_frame *c = NULL;
      hr = new_frame(l, k, f, depth + 1, &c);
      rm_unref(c);
    } else if (is(k, "Mesh")) {
      hr = frame_mesh(l, k, f);
    }
    if (hr != D3DRM_OK)
      return hr;
  }
  return D3DRM_OK;
}

/* Adds the keys of an AnimationKey data object to an animation. The key
 * types of the file are 0 (rotation), 1 (scale), 2 (position) and 4
 * (matrix). */
static HRESULT anim_keys(rm_anim *a, rm_xnode *k) {
  long type = count(k, 0), nk = count(k, 1), i;
  unsigned p = 2;
  if (type < 0 || nk < 0)
    return D3DRMERR_BADFILE;
  for (i = 0; i < nk; i++) {
    D3DVALUE t = (D3DVALUE)num(k, p), v[16];
    long nv = count(k, p + 1), j;
    HRESULT hr = D3DRM_OK;
    if (nv < 0 || nv > 16 || p + 2 + (unsigned long)nv > k->nnum)
      return D3DRMERR_BADFILE;
    for (j = 0; j < 16; j++)
      v[j] = j < nv ? (D3DVALUE)num(k, p + 2 + (unsigned)j) : 0.0f;
    p += 2 + (unsigned)nv;
    if (type == 0 && nv >= 4) {
      D3DRMQUATERNION q;
      q.s = v[0];
      q.v = rm_vec(v[1], v[2], v[3]);
      hr = rm_anim_AddRotateKey(a, t, &q);
    } else if (type == 1 && nv >= 3) {
      hr = rm_anim_AddScaleKey(a, t, v[0], v[1], v[2]);
    } else if (type == 2 && nv >= 3) {
      hr = rm_anim_AddPositionKey(a, t, v[0], v[1], v[2]);
    } else if (type == 4 && nv >= 16) {
      /* A matrix: a scale, a rotation and a position. */
      D3DRMMATRIX4D m;
      D3DRMQUATERNION q;
      D3DVALUE s[3];
      int r, c;
      rm_identity(m);
      for (r = 0; r < 3; r++) {
        D3DVECTOR row = rm_vec(v[r * 4], v[r * 4 + 1], v[r * 4 + 2]);
        s[r] = (D3DVALUE)sqrt(rm_dot(&row, &row));
        for (c = 0; c < 3; c++)
          m[r][c] = s[r] > 0.0f ? v[r * 4 + c] / s[r] : 0.0f;
      }
      D3DRMQuaternionFromMatrix(&q, m);
      hr = rm_anim_AddRotateKey(a, t, &q);
      if (hr == D3DRM_OK)
        hr = rm_anim_AddScaleKey(a, t, s[0], s[1], s[2]);
      if (hr == D3DRM_OK)
        hr = rm_anim_AddPositionKey(a, t, v[12], v[13], v[14]);
    }
    if (hr != D3DRM_OK)
      return hr;
  }
  return D3DRM_OK;
}

/* Gives the frame of an animation: the frame that the load made from
 * the data object, or an object with the same name. */
static rm_frame *anim_frame(xload *l, rm_xnode *k) {
  rm_frame *f = (rm_frame *)made(l, k);
  rm_obj *o = NULL;
  if (f || !k->name)
    return f;
  if (rm_d3drm_GetNamedObject(l->rm, k->name, &o) != D3DRM_OK)
    return NULL;
  rm_unref(o);
  return o->kind == RM_KIND_FRAME ? (rm_frame *)o : NULL;
}

/* Reads an Animation data object into an animation. */
static HRESULT animation(xload *l, rm_xnode *n, rm_anim *a) {
  unsigned i;
  if (n->name)
    rm_obj_SetName(&a->hdr, n->name);
  for (i = 0; i < n->nkids; i++) {
    rm_xnode *k = rm_x_deref(n->kids[i]);
    HRESULT hr = D3DRM_OK;
    if (is(k, "Frame")) {
      rm_anim_SetFrame(a, anim_frame(l, k));
    } else if (is(k, "AnimationKey")) {
      hr = anim_keys(a, k);
    } else if (is(k, "AnimationOptions")) {
      D3DRMANIMATIONOPTIONS o = num(k, 0) != 0.0 ? D3DRMANIMATION_OPEN : D3DRMANIMATION_CLOSED;
      o |= num(k, 1) != 0.0 ? D3DRMANIMATION_LINEARPOSITION : D3DRMANIMATION_SPLINEPOSITION;
      a->options = o;
    }
    if (hr != D3DRM_OK)
      return hr;
  }
  return D3DRM_OK;
}

/* Reads an AnimationSet data object into an animation set. */
static HRESULT animation_set(xload *l, rm_xnode *n, rm_aset *s) {
  unsigned i;
  if (n->name && !s->hdr.name)
    rm_obj_SetName(&s->hdr, n->name);
  for (i = 0; i < n->nkids; i++) {
    rm_xnode *k = rm_x_deref(n->kids[i]);
    rm_anim *a;
    HRESULT hr;
    if (!is(k, "Animation"))
      continue;
    a = rm_anim_new(l->rm);
    if (!a)
      return D3DRMERR_BADALLOC;
    hr = animation(l, k, a);
    if (hr == D3DRM_OK)
      hr = rm_aset_AddAnimation(s, a);
    rm_unref(a);
    if (hr != D3DRM_OK)
      return hr;
  }
  return D3DRM_OK;
}

/* Gives 1 when the load options select a data object. pos is the
 * position of the object among the objects of its kind. */
static int selected(const rm_xnode *n, unsigned pos, LPVOID name, D3DRMLOADOPTIONS opt) {
  if (opt & D3DRMLOAD_BYNAME)
    return name && n->name && strcmp(n->name, (const char *)name) == 0;
  if (opt & D3DRMLOAD_BYPOSITION)
    return name && pos == *(const DWORD *)name;
  if (opt & D3DRMLOAD_BYGUID)
    return name && n->has_guid && rm_guid_eq(&n->guid, (const GUID *)name);
  return 1;
}

/* Gives 1 when the load options load only one object. */
static int only_one(D3DRMLOADOPTIONS opt) {
  return (opt & (D3DRMLOAD_BYNAME | D3DRMLOAD_BYPOSITION | D3DRMLOAD_BYGUID |
                 D3DRMLOAD_FIRST)) != 0;
}

/* Reads and parses the source of a load. */
static HRESULT open_source(xload *l, LPVOID src, rm_xnode **root) {
  unsigned char *d;
  long n = 0;
  HRESULT hr;
  *root = NULL;
  if (!src)
    return D3DRMERR_BADVALUE;
  switch (l->opt & 0x0F) {
  case D3DRMLOAD_FROMFILE: {
    const char *name = (const char *)src, *s;
    size_t a = 0;
    for (s = name; *s; s++)
      if (*s == '/' || *s == '\\')
        a = (size_t)(s - name) + 1;
    if (a < sizeof(l->dir)) {
      memcpy(l->dir, name, a);
      l->dir[a] = 0;
    }
    d = rm_read_file(l->rm, name, &n);
    if (!d)
      return D3DRMERR_FILENOTFOUND;
    hr = rm_x_parse(d, n, root);
    free(d);
    return hr;
  }
  case D3DRMLOAD_FROMMEMORY: {
    const D3DRMLOADMEMORY *m = (const D3DRMLOADMEMORY *)src;
    if (!m->lpMemory)
      return D3DRMERR_BADVALUE;
    return rm_x_parse((const unsigned char *)m->lpMemory, (long)m->dSize, root);
  }
  case D3DRMLOAD_FROMRESOURCE:
    /* The library has no resources. */
    return D3DRMERR_FILENOTFOUND;
  default:
    return E_NOTIMPL;
  }
}

/* Starts a load. */
static void load_start(xload *l, rm_d3drm *rm, D3DRMLOADOPTIONS opt, D3DRMLOADTEXTURECALLBACK tcb,
                       D3DRMLOADTEXTURE3CALLBACK tcb3, LPVOID targ) {
  memset(l, 0, sizeof(*l));
  l->rm = rm;
  l->opt = opt;
  l->tcb = tcb;
  l->tcb3 = tcb3;
  l->targ = targ;
}

/* Finds the Mesh data objects in a node and in its frames, in order. */
static rm_xnode *find_mesh(rm_xnode *n, LPVOID name, D3DRMLOADOPTIONS opt, unsigned *pos,
                           int depth) {
  unsigned i;
  if (depth > MAX_FRAMES)
    return NULL;
  for (i = 0; i < n->nkids; i++) {
    rm_xnode *k = n->kids[i];
    if (!k->type)
      continue;
    if (is(k, "Mesh")) {
      if (selected(k, (*pos)++, name, opt))
        return k;
    } else if (is(k, "Frame")) {
      rm_xnode *m = find_mesh(k, name, opt, pos, depth + 1);
      if (m)
        return m;
    }
  }
  return NULL;
}

/* Loads the first selected mesh of a file into a mesh builder. */
static HRESULT mb_load(rm_mb *mb, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                       D3DRMLOADTEXTURECALLBACK cb, D3DRMLOADTEXTURE3CALLBACK cb3, LPVOID arg) {
  xload l;
  rm_xnode *root, *m;
  unsigned pos = 0;
  HRESULT hr;
  load_start(&l, mb->hdr.rm, opt, cb, cb3, arg);
  hr = open_source(&l, src, &root);
  if (hr != D3DRM_OK)
    return hr;
  m = find_mesh(root, name, opt, &pos, 0);
  if (!m) {
    hr = D3DRMERR_NOTFOUND;
  } else {
    rm_mb_Empty(mb, 0);
    hr = mesh(&l, m, mb);
  }
  load_end(&l);
  rm_x_free(root);
  return hr;
}

/* IDirect3DRMMeshBuilder::Load: loads the first mesh of a file, or the
 * mesh that the options select. */
HRESULT rm_mb_Load(rm_mb *mb, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                   D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) {
  return mb_load(mb, src, name, opt, cb, NULL, arg);
}

/* IDirect3DRMMeshBuilder3::Load. */
HRESULT rm_mb_Load3(rm_mb *mb, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                    D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) {
  return mb_load(mb, src, name, opt, NULL, cb, arg);
}

/* Loads the selected frames and meshes of a file into a frame: a frame
 * becomes a child frame, and a mesh becomes a visual. */
static HRESULT frame_load(rm_frame *f, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                          D3DRMLOADTEXTURECALLBACK cb, D3DRMLOADTEXTURE3CALLBACK cb3,
                          LPVOID arg) {
  xload l;
  rm_xnode *root;
  unsigned i, pf = 0, pm = 0;
  int loaded = 0;
  HRESULT hr;
  load_start(&l, f->hdr.rm, opt, cb, cb3, arg);
  hr = open_source(&l, src, &root);
  if (hr != D3DRM_OK)
    return hr;
  for (i = 0; i < root->nkids && hr == D3DRM_OK; i++) {
    rm_xnode *k = root->kids[i];
    if (is(k, "Frame") && selected(k, pf++, name, opt)) {
      rm_frame *c = NULL;
      hr = new_frame(&l, k, f, 1, &c);
      rm_unref(c);
    } else if (is(k, "Mesh") && selected(k, pm++, name, opt)) {
      hr = frame_mesh(&l, k, f);
    } else {
      continue;
    }
    loaded++;
    if (only_one(opt))
      break;
  }
  if (hr == D3DRM_OK && !loaded)
    hr = D3DRMERR_NOTFOUND;
  load_end(&l);
  rm_x_free(root);
  return hr;
}

/* IDirect3DRMFrame::Load: loads the frames and the meshes of a file into
 * the frame. */
HRESULT rm_frame_Load(rm_frame *f, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                      D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) {
  return frame_load(f, src, name, opt, cb, NULL, arg);
}

/* IDirect3DRMFrame3::Load. */
HRESULT rm_frame_Load3(rm_frame *f, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                       D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) {
  return frame_load(f, src, name, opt, NULL, cb, arg);
}

/* Loads an animation set of a file. With a parent frame, the frames of
 * the file become its children first, and the animations move them. */
static HRESULT aset_load(rm_aset *s, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                         D3DRMLOADTEXTURECALLBACK cb, D3DRMLOADTEXTURE3CALLBACK cb3, LPVOID arg,
                         rm_frame *parent) {
  xload l;
  rm_xnode *root;
  unsigned i, pos = 0;
  int loaded = 0;
  HRESULT hr;
  load_start(&l, s->hdr.rm, opt, cb, cb3, arg);
  hr = open_source(&l, src, &root);
  if (hr != D3DRM_OK)
    return hr;
  for (i = 0; i < root->nkids && hr == D3DRM_OK && parent; i++)
    if (is(root->kids[i], "Frame")) {
      rm_frame *c = NULL;
      hr = new_frame(&l, root->kids[i], parent, 1, &c);
      rm_unref(c);
    }
  for (i = 0; i < root->nkids && hr == D3DRM_OK && !loaded; i++) {
    rm_xnode *k = root->kids[i];
    if (is(k, "AnimationSet") && selected(k, pos++, name, opt)) {
      hr = animation_set(&l, k, s);
      loaded = 1;
    }
  }
  if (hr == D3DRM_OK && !loaded)
    hr = D3DRMERR_NOTFOUND;
  load_end(&l);
  rm_x_free(root);
  return hr;
}

/* IDirect3DRMAnimationSet::Load: loads the first animation set of a file,
 * or the one that the options select. */
HRESULT rm_aset_Load(rm_aset *s, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                     D3DRMLOADTEXTURECALLBACK cb, LPVOID arg, rm_frame *parent) {
  return aset_load(s, src, name, opt, cb, NULL, arg, parent);
}

/* IDirect3DRMAnimationSet2::Load. */
HRESULT rm_aset_Load2(rm_aset *s, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                      D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg, rm_frame *parent) {
  return aset_load(s, src, name, opt, NULL, cb, arg, parent);
}

/* The interfaces of the frames and of the mesh builders, for
 * IDirect3DRM::Load. */
static const IID *const frame_iids[] = {&IID_IDirect3DRMFrame, &IID_IDirect3DRMFrame2,
                                        &IID_IDirect3DRMFrame3, NULL};
static const IID *const mesh_iids[] = {&IID_IDirect3DRMMeshBuilder,
                                       &IID_IDirect3DRMMeshBuilder2,
                                       &IID_IDirect3DRMMeshBuilder3, NULL};
static const IID *const aset_iids[] = {&IID_IDirect3DRMAnimationSet,
                                       &IID_IDirect3DRMAnimationSet2, NULL};

/* Gives the first interface of iids that is in the list of a kind, or
 * NULL. */
static const IID *wanted(LPIID FAR *iids, DWORD n, const IID *const *kind) {
  DWORD i;
  int k;
  for (i = 0; i < n; i++)
    for (k = 0; kind[k]; k++)
      if (iids[i] && rm_guid_eq(iids[i], kind[k]))
        return iids[i];
  return NULL;
}

/* Gives an object of a load to the load callback, with an interface. */
static HRESULT give(rm_obj *o, const IID *iid, D3DRMLOADCALLBACK cb, LPVOID arg) {
  void *p = NULL;
  HRESULT hr = rm_query(o, iid, &p);
  if (hr == D3DRM_OK) {
    cb((LPDIRECT3DRMOBJECT)p, (REFIID)iid, arg);
    rm_unref(o);
  }
  return hr;
}

/* Loads the selected objects of a file and gives each one to the
 * callback. The frames and the meshes come first; then the animation
 * sets, which move the frames of the same load. */
static HRESULT d3drm_load(rm_d3drm *rm, LPVOID src, LPVOID name, LPIID FAR *iids, DWORD n,
                          D3DRMLOADOPTIONS opt, D3DRMLOADCALLBACK cb, LPVOID arg,
                          D3DRMLOADTEXTURECALLBACK tcb, D3DRMLOADTEXTURE3CALLBACK tcb3,
                          LPVOID targ, rm_frame *parent) {
  xload l;
  rm_xnode *root;
  const IID *fi, *mi, *ai;
  unsigned i, pf = 0, pm = 0, pa = 0;
  int loaded = 0, pass;
  HRESULT hr;
  if (!iids || !cb)
    return D3DRMERR_BADVALUE;
  fi = wanted(iids, n, frame_iids);
  mi = wanted(iids, n, mesh_iids);
  ai = wanted(iids, n, aset_iids);
  load_start(&l, rm, opt, tcb, tcb3, targ);
  hr = open_source(&l, src, &root);
  if (hr != D3DRM_OK)
    return hr;
  for (pass = 0; pass < 2; pass++) {
    for (i = 0; i < root->nkids && hr == D3DRM_OK; i++) {
      rm_xnode *k = root->kids[i];
      rm_obj *o = NULL;
      const IID *iid;
      if (only_one(opt) && loaded)
        break;
      if (pass == 0 && fi && is(k, "Frame") && selected(k, pf++, name, opt)) {
        rm_frame *f = NULL;
        hr = new_frame(&l, k, parent, 1, &f);
        o = f ? &f->hdr : NULL;
        iid = fi;
      } else if (pass == 0 && mi && is(k, "Mesh") && selected(k, pm++, name, opt)) {
        rm_mb *mb = NULL;
        hr = mesh_builder(&l, k, &mb);
        o = mb ? &mb->hdr : NULL;
        iid = mi;
      } else if (pass == 1 && ai && is(k, "AnimationSet") && selected(k, pa++, name, opt)) {
        rm_aset *s = rm_aset_new(rm);
        hr = s ? animation_set(&l, k, s) : D3DRMERR_BADALLOC;
        o = s ? &s->hdr : NULL;
        iid = ai;
      } else {
        continue;
      }
      if (hr == D3DRM_OK)
        hr = give(o, iid, cb, arg);
      rm_unref(o);
      loaded++;
    }
  }
  if (hr == D3DRM_OK && !loaded)
    hr = D3DRMERR_NOTFOUND;
  load_end(&l);
  rm_x_free(root);
  return hr;
}

/* IDirect3DRM::Load: loads the frames, the meshes and the animation sets
 * of a file. Each
 * object goes to the callback with the interface of iids for its kind. */
HRESULT rm_d3drm_Load(rm_d3drm *rm, LPVOID src, LPVOID name, LPIID FAR *iids, DWORD n,
                      D3DRMLOADOPTIONS opt, D3DRMLOADCALLBACK cb, LPVOID arg,
                      D3DRMLOADTEXTURECALLBACK tcb, LPVOID targ, rm_frame *parent) {
  return d3drm_load(rm, src, name, iids, n, opt, cb, arg, tcb, NULL, targ, parent);
}

/* IDirect3DRM3::Load. */
HRESULT rm_d3drm_Load3(rm_d3drm *rm, LPVOID src, LPVOID name, LPIID FAR *iids, DWORD n,
                       D3DRMLOADOPTIONS opt, D3DRMLOADCALLBACK cb, LPVOID arg,
                       D3DRMLOADTEXTURE3CALLBACK tcb, LPVOID targ, rm_frame *parent) {
  return d3drm_load(rm, src, name, iids, n, opt, cb, arg, NULL, tcb, targ, parent);
}
