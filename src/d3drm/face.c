/* face.c - the faces of retained mode.
 *
 * A face of a mesh builder refers to the vertices and the normals of
 * the mesh builder by index. A face that is not in a mesh builder keeps
 * its own vertices; IDirect3DRMMeshBuilder::AddFace copies them into the
 * mesh builder.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases the contents of a face. */
static void face_free(rm_obj *o) {
  rm_face *f = (rm_face *)o;
  free(f->vi);
  free(f->ni);
  free(f->pos);
  free(f->nrm);
  free(f->uv);
  rm_unref(f->material);
  rm_unref(f->texture);
}

/* Makes a face. */
rm_face *rm_face_new(rm_d3drm *rm) {
  rm_face *f = (rm_face *)rm_obj_new(rm, RM_KIND_FACE, sizeof(rm_face), offsetof(rm_face, if1),
                                     "Face", face_free);
  if (f)
    f->color = 0xFFFFFFFFUL;
  return f;
}

/* Makes room for one more vertex in a face. Gives 0, or -1 when no
 * memory. */
int rm_face_grow(rm_face *f) {
  int cap;
  if (f->n < f->cap)
    return 0;
  cap = f->cap ? f->cap * 2 : 4;
#define GROW(p, k)                                                                                 \
  do {                                                                                             \
    void *q = realloc(p, (size_t)cap * (k) * sizeof(*(p)));                                        \
    if (!q)                                                                                        \
      return -1;                                                                                   \
    memcpy(&(p), &q, sizeof(q));                                                                   \
  } while (0)
  GROW(f->vi, 1);
  GROW(f->ni, 1);
  GROW(f->pos, 1);
  GROW(f->nrm, 1);
  GROW(f->uv, 2);
#undef GROW
  f->cap = cap;
  return 0;
}

/* Gives the position of vertex i of a face. */
D3DVECTOR rm_face_pos(rm_face *f, int i) {
  if (f->mb)
    return f->mb->verts[f->vi[i]].p;
  return f->pos[i];
}

/* Gives the normal of a face from its first vertices, or (0, 0, 0). */
D3DVECTOR rm_face_normal(rm_face *f) {
  /* Newell's method: it also works for a polygon that is not flat. */
  D3DVECTOR n = rm_vec(0.0f, 0.0f, 0.0f);
  int i;
  for (i = 0; i < f->n; i++) {
    D3DVECTOR a = rm_face_pos(f, i), b = rm_face_pos(f, (i + 1) % f->n);
    n.x += (a.y - b.y) * (a.z + b.z);
    n.y += (a.z - b.z) * (a.x + b.x);
    n.z += (a.x - b.x) * (a.y + b.y);
  }
  return rm_norm(n);
}

/* Gives the normal of vertex i of a face (the face normal when the
 * vertex has no normal). */
D3DVECTOR rm_face_vnormal(rm_face *f, int i) {
  if (f->mb) {
    if (f->ni[i] >= 0 && f->ni[i] < f->mb->nnorms)
      return f->mb->norms[f->ni[i]];
  } else if (f->nrm[i].x != 0.0f || f->nrm[i].y != 0.0f || f->nrm[i].z != 0.0f) {
    return f->nrm[i];
  }
  return rm_face_normal(f);
}

/* Gives the texture coordinates of vertex i of a face. */
static void face_uv(rm_face *f, int i, D3DVALUE *u, D3DVALUE *v) {
  if (f->mb) {
    *u = f->mb->verts[f->vi[i]].u;
    *v = f->mb->verts[f->vi[i]].v;
  } else {
    *u = f->uv[2 * i];
    *v = f->uv[2 * i + 1];
  }
}

/* Makes a face keep its own vertices: its mesh builder goes away. */
void rm_face_detach(rm_face *f) {
  int i;
  if (!f->mb)
    return;
  for (i = 0; i < f->n; i++) {
    f->nrm[i] = f->ni[i] >= 0 && f->ni[i] < f->mb->nnorms ? f->mb->norms[f->ni[i]]
                                                           : rm_vec(0.0f, 0.0f, 0.0f);
    face_uv(f, i, &f->uv[2 * i], &f->uv[2 * i + 1]);
    f->pos[i] = f->mb->verts[f->vi[i]].p;
  }
  f->mb = NULL;
}

/* IDirect3DRMFace::AddVertex. */
HRESULT rm_face_AddVertex(rm_face *f, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  if (rm_face_grow(f))
    return D3DRMERR_BADALLOC;
  if (f->mb) {
    int v = rm_mb_AddVertex(f->mb, x, y, z);
    if (v < 0)
      return D3DRMERR_BADALLOC;
    f->vi[f->n] = v;
    f->ni[f->n] = -1;
  } else {
    f->pos[f->n] = rm_vec(x, y, z);
    f->nrm[f->n] = rm_vec(0.0f, 0.0f, 0.0f);
    f->uv[2 * f->n] = f->uv[2 * f->n + 1] = 0.0f;
    f->vi[f->n] = f->ni[f->n] = -1;
  }
  f->n++;
  return D3DRM_OK;
}

/* IDirect3DRMFace::AddVertexAndNormalIndexed: a vertex and a normal of
 * the mesh builder of the face. */
HRESULT rm_face_AddVertexAndNormalIndexed(rm_face *f, DWORD v, DWORD n) {
  if (!f->mb)
    return D3DRMERR_BADOBJECT;
  if (v >= (DWORD)f->mb->nverts || n >= (DWORD)f->mb->nnorms)
    return D3DRMERR_BADVALUE;
  if (rm_face_grow(f))
    return D3DRMERR_BADALLOC;
  f->vi[f->n] = (int)v;
  f->ni[f->n] = (int)n;
  f->n++;
  return D3DRM_OK;
}

/* IDirect3DRMFace::SetColor. */
HRESULT rm_face_SetColor(rm_face *f, D3DCOLOR c) {
  f->color = c;
  return D3DRM_OK;
}

/* IDirect3DRMFace::SetColorRGB. */
HRESULT rm_face_SetColorRGB(rm_face *f, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  f->color = D3DRMCreateColorRGB(r, g, b);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetColor. */
D3DCOLOR rm_face_GetColor(rm_face *f) {
  return f->color;
}

/* IDirect3DRMFace::SetMaterial. */
HRESULT rm_face_SetMaterial(rm_face *f, rm_mat *m) {
  rm_assign(&f->material, m);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetMaterial. */
HRESULT rm_face_GetMaterial(rm_face *f, rm_mat **out) {
  rm_ref(f->material);
  *out = f->material;
  return D3DRM_OK;
}

/* IDirect3DRMFace::SetTexture. */
HRESULT rm_face_SetTexture(rm_face *f, rm_tex *t) {
  rm_assign(&f->texture, t);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetTexture. */
HRESULT rm_face_GetTexture(rm_face *f, rm_tex **out) {
  rm_ref(f->texture);
  *out = f->texture;
  return D3DRM_OK;
}

/* IDirect3DRMFace::SetTextureTopology. */
HRESULT rm_face_SetTextureTopology(rm_face *f, BOOL u, BOOL v) {
  f->wrap_u = u;
  f->wrap_v = v;
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetTextureTopology. */
HRESULT rm_face_GetTextureTopology(rm_face *f, BOOL FAR *u, BOOL FAR *v) {
  if (!u || !v)
    return D3DRMERR_BADVALUE;
  *u = f->wrap_u;
  *v = f->wrap_v;
  return D3DRM_OK;
}

/* IDirect3DRMFace::SetTextureCoordinates: of vertex i of the face. */
HRESULT rm_face_SetTextureCoordinates(rm_face *f, DWORD i, D3DVALUE u, D3DVALUE v) {
  if (i >= (DWORD)f->n)
    return D3DRMERR_BADVALUE;
  if (f->mb) {
    f->mb->verts[f->vi[i]].u = u;
    f->mb->verts[f->vi[i]].v = v;
  } else {
    f->uv[2 * i] = u;
    f->uv[2 * i + 1] = v;
  }
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetTextureCoordinates. */
HRESULT rm_face_GetTextureCoordinates(rm_face *f, DWORD i, D3DVALUE FAR *u, D3DVALUE FAR *v) {
  if (i >= (DWORD)f->n || !u || !v)
    return D3DRMERR_BADVALUE;
  face_uv(f, (int)i, u, v);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetTextureCoordinateIndex: the vertex of the mesh
 * builder that has the coordinates of vertex i. */
int rm_face_GetTextureCoordinateIndex(rm_face *f, DWORD i) {
  return rm_face_GetVertexIndex(f, i);
}

/* IDirect3DRMFace::GetNormal. */
HRESULT rm_face_GetNormal(rm_face *f, LPD3DVECTOR n) {
  if (!n)
    return D3DRMERR_BADVALUE;
  *n = rm_face_normal(f);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetVertexCount. */
int rm_face_GetVertexCount(rm_face *f) {
  return f->n;
}

/* IDirect3DRMFace::GetVertexIndex: the vertex of the mesh builder. */
int rm_face_GetVertexIndex(rm_face *f, DWORD i) {
  if (i >= (DWORD)f->n)
    return -1;
  return f->mb ? f->vi[i] : (int)i;
}

/* IDirect3DRMFace::GetVertex. */
HRESULT rm_face_GetVertex(rm_face *f, DWORD i, LPD3DVECTOR p, LPD3DVECTOR n) {
  if (i >= (DWORD)f->n)
    return D3DRMERR_BADVALUE;
  if (p)
    *p = rm_face_pos(f, (int)i);
  if (n)
    *n = rm_face_vnormal(f, (int)i);
  return D3DRM_OK;
}

/* IDirect3DRMFace::GetVertices. */
HRESULT rm_face_GetVertices(rm_face *f, DWORD FAR *count, LPD3DVECTOR p, LPD3DVECTOR n) {
  int i;
  if (!count)
    return D3DRMERR_BADVALUE;
  if (p || n) {
    if (*count < (DWORD)f->n)
      return D3DRMERR_BADVALUE;
    for (i = 0; i < f->n; i++) {
      if (p)
        p[i] = rm_face_pos(f, i);
      if (n)
        n[i] = rm_face_vnormal(f, i);
    }
  }
  *count = (DWORD)f->n;
  return D3DRM_OK;
}
