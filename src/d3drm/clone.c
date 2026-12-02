/* clone.c - IDirect3DRMObject::Clone of Direct3D retained mode.
 *
 * A clone is a new object with a copy of the data of the object. The
 * clone of a frame has clones of the child frames, and shares the
 * visuals and the lights. The clone of a mesh builder has clones of its
 * faces and sub-meshes.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* The maximum depth of a frame hierarchy or a mesh builder hierarchy. */
#define MAX_DEPTH 64

/* Copies a block of memory. Sets *bad when there is no memory. NULL or
 * an empty block gives NULL. */
static void *dup_mem(const void *p, size_t n, int *bad) {
  void *q;
  if (!p || n == 0)
    return NULL;
  q = malloc(n);
  if (!q) {
    *bad = 1;
    return NULL;
  }
  memcpy(q, p, n);
  return q;
}

/* Copies the name and the application data of an object to its new
 * object. */
static void copy_name(rm_obj *n, const rm_obj *o, int *bad) {
  n->appdata = o->appdata;
  if (o->name)
    n->name = (char *)dup_mem(o->name, strlen(o->name) + 1, bad);
}

/* Copies the data after the common part from an object to its new
 * object, and the name and the application data. */
static void copy_body(rm_obj *n, const rm_obj *o, size_t size, int *bad) {
  memcpy((char *)n + sizeof(rm_obj), (const char *)o + sizeof(rm_obj), size - sizeof(rm_obj));
  copy_name(n, o, bad);
}

/* Adds a reference to each object of a list to a new list. Sets *bad
 * when there is no memory. */
static void dup_list(rm_list *dst, const rm_list *src, int *bad) {
  int i;
  memset(dst, 0, sizeof(*dst));
  for (i = 0; i < src->n && !*bad; i++)
    if (rm_list_add(dst, src->v[i], 1))
      *bad = 1;
}

/* Makes a clone of a face. A face of a mesh builder goes to the mesh
 * builder mb, or keeps its own vertices when mb is NULL. */
static rm_face *clone_face(rm_face *f, rm_mb *mb, int *bad) {
  rm_face *n = rm_face_new(f->hdr.rm);
  size_t cap;
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &f->hdr, sizeof(*f), bad);
  cap = (size_t)f->cap;
  n->mb = NULL;
  n->vi = (int *)dup_mem(f->vi, cap * sizeof(int), bad);
  n->ni = (int *)dup_mem(f->ni, cap * sizeof(int), bad);
  n->pos = (D3DVECTOR *)dup_mem(f->pos, cap * sizeof(D3DVECTOR), bad);
  n->nrm = (D3DVECTOR *)dup_mem(f->nrm, cap * sizeof(D3DVECTOR), bad);
  n->uv = (D3DVALUE *)dup_mem(f->uv, cap * 2 * sizeof(D3DVALUE), bad);
  rm_ref(n->material);
  rm_ref(n->texture);
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  if (f->mb && mb) {
    n->mb = mb;
  } else if (f->mb) {
    /* Take the vertices from the mesh builder of the face. */
    n->mb = f->mb;
    rm_face_detach(n);
  }
  return n;
}

/* Makes a clone of a mesh builder, its faces and its sub-meshes. */
static rm_mb *clone_mb(rm_mb *mb, int depth, int *bad) {
  rm_mb *n;
  int i;
  if (depth > MAX_DEPTH) {
    *bad = 1;
    return NULL;
  }
  n = rm_mb_new(mb->hdr.rm);
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &mb->hdr, sizeof(*mb), bad);
  memset(&n->faces, 0, sizeof(n->faces));
  memset(&n->subs, 0, sizeof(n->subs));
  n->parent = NULL;
  n->verts = (rm_vertex *)dup_mem(mb->verts, (size_t)mb->capverts * sizeof(rm_vertex), bad);
  n->norms = (D3DVECTOR *)dup_mem(mb->norms, (size_t)mb->capnorms * sizeof(D3DVECTOR), bad);
  if (!n->verts)
    n->nverts = n->capverts = 0;
  if (!n->norms)
    n->nnorms = n->capnorms = 0;
  for (i = 0; i < mb->faces.n && !*bad; i++) {
    rm_face *f = clone_face((rm_face *)mb->faces.v[i], n, bad);
    if (f && rm_list_add(&n->faces, f, 0)) {
      f->mb = NULL;
      rm_unref(f);
      *bad = 1;
    }
  }
  for (i = 0; i < mb->subs.n && !*bad; i++) {
    rm_mb *s = clone_mb((rm_mb *)mb->subs.v[i], depth + 1, bad);
    if (s && rm_list_add(&n->subs, s, 0)) {
      rm_unref(s);
      *bad = 1;
    } else if (s) {
      s->parent = n;
    }
  }
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of a mesh and its groups. */
static rm_mesh *clone_mesh(rm_mesh *m, int *bad) {
  rm_mesh *n = rm_mesh_new(m->hdr.rm);
  unsigned g;
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &m->hdr, sizeof(*m), bad);
  n->groups = NULL;
  n->ngroups = 0;
  if (m->ngroups) {
    n->groups = (rm_group *)calloc(m->ngroups, sizeof(rm_group));
    if (!n->groups)
      *bad = 1;
    else
      n->ngroups = m->ngroups;
  }
  for (g = 0; g < n->ngroups && !*bad; g++) {
    rm_group *d = &n->groups[g];
    const rm_group *s = &m->groups[g];
    *d = *s;
    d->verts = (D3DRMVERTEX *)dup_mem(s->verts, s->nverts * sizeof(D3DRMVERTEX), bad);
    d->idx = (unsigned *)dup_mem(s->idx, (s->nidx ? s->nidx : 1) * sizeof(unsigned), bad);
    rm_ref(d->material);
    rm_ref(d->texture);
  }
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of a frame and its child frames. The clone has no
 * parent, and shares the visuals and the lights. */
static rm_frame *clone_frame(rm_frame *f, int depth, int *bad) {
  rm_frame *n;
  int i;
  if (depth > MAX_DEPTH) {
    *bad = 1;
    return NULL;
  }
  n = rm_frame_new(f->hdr.rm);
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &f->hdr, sizeof(*f), bad);
  n->parent = NULL;
  n->move_cbs = NULL;
  memset(&n->children, 0, sizeof(n->children));
  rm_ref(n->material);
  rm_ref(n->texture);
  rm_ref(n->bg_image);
  if (n->bg_depth)
    n->bg_depth->lpVtbl->AddRef(n->bg_depth);
  dup_list(&n->visuals, &f->visuals, bad);
  dup_list(&n->lights, &f->lights, bad);
  for (i = 0; i < f->children.n && !*bad; i++) {
    rm_frame *c = clone_frame((rm_frame *)f->children.v[i], depth + 1, bad);
    if (c && rm_list_add(&n->children, c, 0)) {
      rm_unref(c);
      *bad = 1;
    } else if (c) {
      c->parent = n;
    }
  }
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of an animation and its keys. The clone moves the same
 * frame. */
static rm_anim *clone_anim(rm_anim *a, int *bad) {
  rm_anim *n = rm_anim_new(a->hdr.rm);
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &a->hdr, sizeof(*a), bad);
  n->keys = (rm_key *)dup_mem(a->keys, (size_t)a->capkeys * sizeof(rm_key), bad);
  if (!n->keys)
    n->nkeys = n->capkeys = 0;
  rm_ref(n->frame);
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of an animation set and clones of its animations. */
static rm_aset *clone_aset(rm_aset *s, int *bad) {
  rm_aset *n = rm_aset_new(s->hdr.rm);
  int i;
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &s->hdr, sizeof(*s), bad);
  memset(&n->anims, 0, sizeof(n->anims));
  for (i = 0; i < s->anims.n && !*bad; i++) {
    rm_anim *a = clone_anim((rm_anim *)s->anims.v[i], bad);
    if (a && rm_list_add(&n->anims, a, 0)) {
      rm_unref(a);
      *bad = 1;
    }
  }
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of a light, a material, a user visual, a shadow or a
 * wrap: objects with no memory of their own. */
static rm_obj *clone_plain(rm_obj *o, int *bad) {
  rm_obj *n;
  size_t size;
  if (o->kind == RM_KIND_LIGHT) {
    n = (rm_obj *)rm_light_new(o->rm);
    size = sizeof(rm_light);
  } else if (o->kind == RM_KIND_MAT) {
    n = (rm_obj *)rm_mat_new(o->rm);
    size = sizeof(rm_mat);
  } else if (o->kind == RM_KIND_UVIS) {
    n = (rm_obj *)rm_uvis_new(o->rm);
    size = sizeof(rm_uvis);
  } else if (o->kind == RM_KIND_SHADOW) {
    n = (rm_obj *)rm_shadow_new(o->rm);
    size = sizeof(rm_shadow);
  } else {
    n = (rm_obj *)rm_wrap_new(o->rm);
    size = sizeof(rm_wrap);
  }
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(n, o, size, bad);
  if (o->kind == RM_KIND_WRAP)
    rm_ref(((rm_wrap *)n)->ref);
  if (o->kind == RM_KIND_SHADOW) {
    rm_ref(((rm_shadow *)n)->visual);
    rm_ref(((rm_shadow *)n)->light);
  }
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Makes a clone of an object of any kind that has a clone. */
/* Makes a clone of a clipped visual. The clone has copies of the
 * planes, and shares the visual and the reference frames. */
static rm_clip *clone_clip(rm_clip *c, int *bad) {
  rm_clip *n = rm_clip_new(c->hdr.rm);
  int i;
  if (!n) {
    *bad = 1;
    return NULL;
  }
  copy_body(&n->hdr, &c->hdr, sizeof(*c), bad);
  n->planes = (rm_plane *)dup_mem(c->planes, (size_t)c->capplanes * sizeof(rm_plane), bad);
  if (!n->planes)
    n->nplanes = n->capplanes = 0;
  for (i = 0; i < n->nplanes; i++)
    rm_ref(n->planes[i].ref);
  rm_ref(n->visual);
  if (*bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

HRESULT rm_clone(rm_obj *o, rm_obj **out) {
  int bad = 0;
  rm_obj *n;
  *out = NULL;
  switch (o->kind) {
  case RM_KIND_FRAME:
    n = (rm_obj *)clone_frame((rm_frame *)o, 0, &bad);
    break;
  case RM_KIND_MESH:
    n = (rm_obj *)clone_mesh((rm_mesh *)o, &bad);
    break;
  case RM_KIND_MB:
    n = (rm_obj *)clone_mb((rm_mb *)o, 0, &bad);
    break;
  case RM_KIND_FACE:
    n = (rm_obj *)clone_face((rm_face *)o, NULL, &bad);
    break;
  case RM_KIND_ANIM:
    n = (rm_obj *)clone_anim((rm_anim *)o, &bad);
    break;
  case RM_KIND_ASET:
    n = (rm_obj *)clone_aset((rm_aset *)o, &bad);
    break;
  case RM_KIND_PMESH: {
    rm_pmesh *pm = NULL;
    if (rm_pmesh_Duplicate((rm_pmesh *)o, &pm) != D3DRM_OK)
      return D3DRMERR_BADALLOC;
    copy_name(&pm->hdr, o, &bad);
    n = &pm->hdr;
    if (bad) {
      rm_unref(n);
      n = NULL;
    }
    break;
  }
  case RM_KIND_LIGHT:
  case RM_KIND_MAT:
  case RM_KIND_WRAP:
  case RM_KIND_UVIS:
  case RM_KIND_SHADOW:
    n = clone_plain(o, &bad);
    break;
  case RM_KIND_CLIP:
    n = (rm_obj *)clone_clip((rm_clip *)o, &bad);
    break;
  case RM_KIND_TEX:
    n = (rm_obj *)rm_tex_clone((rm_tex *)o);
    break;
  case RM_KIND_VP:
    if (!((rm_vp *)o)->dev)
      return D3DRMERR_BADOBJECT;
    n = (rm_obj *)rm_vp_clone((rm_vp *)o);
    break;
  case RM_KIND_DEV:
    n = (rm_obj *)rm_dev_clone((rm_dev *)o);
    break;
  case RM_KIND_IK_VP:
  case RM_KIND_IK_FRAME:
  case RM_KIND_IK_MESH:
  case RM_KIND_IK_LIGHT:
  case RM_KIND_IK_MAT:
  case RM_KIND_IK_TEX:
    n = (rm_obj *)rm_ik_clone((rm_ik *)o);
    break;
  default:
    return E_NOTIMPL;
  }
  if (!n)
    return D3DRMERR_BADALLOC;
  if (o->kind == RM_KIND_TEX || o->kind == RM_KIND_VP || o->kind == RM_KIND_DEV ||
      (o->kind >= RM_KIND_IK_VP && o->kind <= RM_KIND_IK_TEX)) {
    copy_name(n, o, &bad);
    if (bad) {
      rm_unref(n);
      return D3DRMERR_BADALLOC;
    }
  }
  *out = n;
  return D3DRM_OK;
}
