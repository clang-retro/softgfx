/* mb.c - the mesh builders of retained mode.
 *
 * A mesh builder has a list of vertices (a position, texture
 * coordinates and a color), a list of normals, and a list of faces. A
 * face refers to the vertices and the normals by index.
 *
 * The face data of AddFaces and GetVertices is a list of DWORDs: for
 * each face, the vertex count, then the vertex indices (with normals:
 * pairs of a vertex index and a normal index). A 0 ends the list.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* Releases the contents of a mesh builder. */
static void mb_free(rm_obj *o) {
  rm_mb *mb = (rm_mb *)o;
  int i;
  for (i = 0; i < mb->faces.n; i++)
    rm_face_detach((rm_face *)mb->faces.v[i]);
  rm_list_clear(&mb->faces, 1);
  for (i = 0; i < mb->subs.n; i++)
    ((rm_mb *)mb->subs.v[i])->parent = NULL;
  rm_list_clear(&mb->subs, 1);
  free(mb->verts);
  free(mb->norms);
}

/* Makes a mesh builder. */
rm_mb *rm_mb_new(rm_d3drm *rm) {
  rm_mb *mb = (rm_mb *)rm_obj_new(rm, RM_KIND_MB, sizeof(rm_mb), offsetof(rm_mb, if1),
                                  "Builder", mb_free);
  if (!mb)
    return NULL;
  mb->quality = D3DRMRENDER_GOURAUD;
  mb->persp = FALSE;
  mb->enable = D3DRMMESHBUILDER_RENDERENABLE | D3DRMMESHBUILDER_PICKENABLE;
  return mb;
}

/* Makes room for n more vertices. Gives 0, or -1 when no memory. */
static int need_verts(rm_mb *mb, int n) {
  if (mb->nverts + n > mb->capverts) {
    int cap = mb->capverts ? mb->capverts : 16;
    rm_vertex *v;
    while (cap < mb->nverts + n)
      cap *= 2;
    v = (rm_vertex *)realloc(mb->verts, (size_t)cap * sizeof(*v));
    if (!v)
      return -1;
    mb->verts = v;
    mb->capverts = cap;
  }
  return 0;
}

/* Makes room for n more normals. Gives 0, or -1 when no memory. */
static int need_norms(rm_mb *mb, int n) {
  if (mb->nnorms + n > mb->capnorms) {
    int cap = mb->capnorms ? mb->capnorms : 16;
    D3DVECTOR *v;
    while (cap < mb->nnorms + n)
      cap *= 2;
    v = (D3DVECTOR *)realloc(mb->norms, (size_t)cap * sizeof(*v));
    if (!v)
      return -1;
    mb->norms = v;
    mb->capnorms = cap;
  }
  return 0;
}

/* Adds a face object to the mesh builder (the face is empty, or has
 * indices of this mesh builder). Gives 0, or -1 when no memory. */
static int attach(rm_mb *mb, rm_face *f) {
  if (rm_list_add(&mb->faces, f, 1))
    return -1;
  f->mb = mb;
  return 0;
}

/* ---- Vertices and normals ---- */

/* IDirect3DRMMeshBuilder::AddVertex. Gives the index of the vertex. */
int rm_mb_AddVertex(rm_mb *mb, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  rm_vertex *v;
  if (need_verts(mb, 1))
    return -1;
  v = &mb->verts[mb->nverts];
  v->p = rm_vec(x, y, z);
  v->u = v->v = 0.0f;
  v->color = 0xFFFFFFFFUL;
  return mb->nverts++;
}

/* IDirect3DRMMeshBuilder::AddNormal. Gives the index of the normal. */
int rm_mb_AddNormal(rm_mb *mb, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  if (need_norms(mb, 1))
    return -1;
  mb->norms[mb->nnorms] = rm_vec(x, y, z);
  return mb->nnorms++;
}

/* IDirect3DRMMeshBuilder::SetVertex. */
HRESULT rm_mb_SetVertex(rm_mb *mb, DWORD i, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  if (i >= (DWORD)mb->nverts)
    return D3DRMERR_BADVALUE;
  mb->verts[i].p = rm_vec(x, y, z);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetVertex (version 3). */
HRESULT rm_mb_GetVertex(rm_mb *mb, DWORD i, LPD3DVECTOR p) {
  if (i >= (DWORD)mb->nverts || !p)
    return D3DRMERR_BADVALUE;
  *p = mb->verts[i].p;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetNormal. */
HRESULT rm_mb_SetNormal(rm_mb *mb, DWORD i, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  if (i >= (DWORD)mb->nnorms)
    return D3DRMERR_BADVALUE;
  mb->norms[i] = rm_vec(x, y, z);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetNormal. */
HRESULT rm_mb_GetNormal(rm_mb *mb, DWORD i, LPD3DVECTOR n) {
  if (i >= (DWORD)mb->nnorms || !n)
    return D3DRMERR_BADVALUE;
  *n = mb->norms[i];
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetVertexCount. */
int rm_mb_GetVertexCount(rm_mb *mb) {
  return mb->nverts;
}

/* IDirect3DRMMeshBuilder3::GetNormalCount. */
int rm_mb_GetNormalCount(rm_mb *mb) {
  return mb->nnorms;
}

/* IDirect3DRMMeshBuilder3::SetVertices: count vertices from index
 * start. */
HRESULT rm_mb_SetVertices(rm_mb *mb, DWORD start, DWORD count, LPD3DVECTOR v) {
  DWORD i;
  if (!v || start + count > (DWORD)mb->nverts || start + count < start)
    return D3DRMERR_BADVALUE;
  for (i = 0; i < count; i++)
    mb->verts[start + i].p = v[i];
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetVertices: vertices from index start. */
HRESULT rm_mb_GetVertices3(rm_mb *mb, DWORD start, DWORD FAR *count, LPD3DVECTOR v) {
  DWORD i, n;
  if (!count || start > (DWORD)mb->nverts)
    return D3DRMERR_BADVALUE;
  n = (DWORD)mb->nverts - start;
  if (v) {
    if (*count < n)
      n = *count;
    for (i = 0; i < n; i++)
      v[i] = mb->verts[start + i].p;
  }
  *count = n;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::SetNormals. */
HRESULT rm_mb_SetNormals(rm_mb *mb, DWORD start, DWORD count, LPD3DVECTOR n) {
  DWORD i;
  if (!n || start + count > (DWORD)mb->nnorms || start + count < start)
    return D3DRMERR_BADVALUE;
  for (i = 0; i < count; i++)
    mb->norms[start + i] = n[i];
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetNormals. */
HRESULT rm_mb_GetNormals(rm_mb *mb, DWORD start, DWORD FAR *count, LPD3DVECTOR n) {
  DWORD i, k;
  if (!count || start > (DWORD)mb->nnorms)
    return D3DRMERR_BADVALUE;
  k = (DWORD)mb->nnorms - start;
  if (n) {
    if (*count < k)
      k = *count;
    for (i = 0; i < k; i++)
      n[i] = mb->norms[start + i];
  }
  *count = k;
  return D3DRM_OK;
}

/* Removes the faces that use a vertex (or a normal) in [start, end),
 * and moves the indices after the range down. */
static void remove_range(rm_mb *mb, int start, int end, int normals) {
  int i, j;
  for (i = mb->faces.n - 1; i >= 0; i--) {
    rm_face *f = (rm_face *)mb->faces.v[i];
    int *x = normals ? f->ni : f->vi, drop = 0;
    for (j = 0; j < f->n; j++) {
      if (x[j] >= start && x[j] < end)
        drop = 1;
      else if (x[j] >= end)
        x[j] -= end - start;
    }
    if (drop && !normals) {
      rm_face_detach(f);
      rm_list_remove(&mb->faces, i, 1);
    } else if (drop) {
      for (j = 0; j < f->n; j++)
        if (x[j] >= start && x[j] < end)
          x[j] = -1;
    }
  }
}

/* IDirect3DRMMeshBuilder3::DeleteVertices: also deletes the faces that
 * use them. */
HRESULT rm_mb_DeleteVertices(rm_mb *mb, DWORD start, DWORD count) {
  if (start + count > (DWORD)mb->nverts || start + count < start)
    return D3DRMERR_BADVALUE;
  remove_range(mb, (int)start, (int)(start + count), 0);
  memmove(&mb->verts[start], &mb->verts[start + count],
          (size_t)((DWORD)mb->nverts - start - count) * sizeof(mb->verts[0]));
  mb->nverts -= (int)count;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::DeleteNormals. */
HRESULT rm_mb_DeleteNormals(rm_mb *mb, DWORD start, DWORD count) {
  if (start + count > (DWORD)mb->nnorms || start + count < start)
    return D3DRMERR_BADVALUE;
  remove_range(mb, (int)start, (int)(start + count), 1);
  memmove(&mb->norms[start], &mb->norms[start + count],
          (size_t)((DWORD)mb->nnorms - start - count) * sizeof(mb->norms[0]));
  mb->nnorms -= (int)count;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::ReserveSpace. */
HRESULT rm_mb_ReserveSpace(rm_mb *mb, DWORD verts, DWORD norms, DWORD faces) {
  (void)faces;
  if (verts > 0x1000000UL || norms > 0x1000000UL)
    return D3DRMERR_BADVALUE;
  if (need_verts(mb, (int)verts) || need_norms(mb, (int)norms))
    return D3DRMERR_BADALLOC;
  return D3DRM_OK;
}

/* ---- Faces ---- */

/* IDirect3DRMMeshBuilder::AddFace: copies the vertices of a face that
 * is not in a mesh builder. */
HRESULT rm_mb_AddFace(rm_mb *mb, rm_face *f) {
  int i;
  if (!f)
    return D3DRMERR_BADOBJECT;
  if (f->mb)
    return D3DRMERR_FACEUSED;
  if (need_verts(mb, f->n) || need_norms(mb, f->n))
    return D3DRMERR_BADALLOC;
  for (i = 0; i < f->n; i++) {
    int v = rm_mb_AddVertex(mb, f->pos[i].x, f->pos[i].y, f->pos[i].z);
    mb->verts[v].u = f->uv[2 * i];
    mb->verts[v].v = f->uv[2 * i + 1];
    f->vi[i] = v;
    f->ni[i] = -1;
    if (f->nrm[i].x != 0.0f || f->nrm[i].y != 0.0f || f->nrm[i].z != 0.0f)
      f->ni[i] = rm_mb_AddNormal(mb, f->nrm[i].x, f->nrm[i].y, f->nrm[i].z);
  }
  if (attach(mb, f))
    return D3DRMERR_BADALLOC;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::AddFaces: adds vertices, normals and the
 * faces of face data. Gives the new faces in an array. */
HRESULT rm_mb_AddFaces(rm_mb *mb, DWORD nv, D3DVECTOR FAR *verts, DWORD nn,
                       D3DVECTOR FAR *norms, DWORD FAR *data, rm_array **out) {
  int v0 = mb->nverts, n0 = mb->nnorms, pairs = nn > 0 && norms;
  DWORD i;
  rm_list made = {NULL, 0, 0};
  HRESULT hr = D3DRM_OK;
  if (!data || (nv && !verts))
    return D3DRMERR_BADVALUE;
  /* Check the face data before a change. */
  for (i = 0; data[i];) {
    DWORD k, c = data[i++];
    for (k = 0; k < c; k++) {
      if (data[i] >= nv)
        return D3DRMERR_BADVALUE;
      i++;
      if (pairs) {
        if (data[i] >= nn)
          return D3DRMERR_BADVALUE;
        i++;
      }
    }
  }
  if (need_verts(mb, (int)nv) || (pairs && need_norms(mb, (int)nn)))
    return D3DRMERR_BADALLOC;
  for (i = 0; i < nv; i++)
    rm_mb_AddVertex(mb, verts[i].x, verts[i].y, verts[i].z);
  for (i = 0; pairs && i < nn; i++)
    rm_mb_AddNormal(mb, norms[i].x, norms[i].y, norms[i].z);
  for (i = 0; data[i] && hr == D3DRM_OK;) {
    DWORD k, c = data[i++];
    rm_face *f = rm_face_new(mb->hdr.rm);
    if (!f || attach(mb, f)) {
      rm_unref(f);
      hr = D3DRMERR_BADALLOC;
      break;
    }
    rm_unref(f);
    rm_list_add(&made, f, 1);
    for (k = 0; k < c; k++) {
      if (rm_face_grow(f)) {
        hr = D3DRMERR_BADALLOC;
        break;
      }
      f->vi[f->n] = v0 + (int)data[i++];
      f->ni[f->n] = pairs ? n0 + (int)data[i++] : -1;
      f->n++;
    }
  }
  if (out && hr == D3DRM_OK) {
    *out = rm_array_new(RM_ARR_FACE, &made);
    if (!*out)
      hr = D3DRMERR_BADALLOC;
  }
  rm_list_clear(&made, 1);
  return hr;
}

/* IDirect3DRMMeshBuilder3::AddFacesIndexed: faces of vertex indices of
 * the mesh builder (the vertex count, then the indices; a 0 ends the
 * list). Gives the index of the first new face and the face count. */
HRESULT rm_mb_AddFacesIndexed(rm_mb *mb, DWORD flags, DWORD FAR *data, DWORD FAR *first,
                              DWORD FAR *count) {
  DWORD i, n = 0;
  (void)flags;
  if (!data)
    return D3DRMERR_BADVALUE;
  for (i = 0; data[i];) {
    DWORD k, c = data[i++];
    for (k = 0; k < c; k++)
      if (data[i++] >= (DWORD)mb->nverts)
        return D3DRMERR_BADVALUE;
  }
  if (first)
    *first = (DWORD)mb->faces.n;
  for (i = 0; data[i];) {
    DWORD k, c = data[i++];
    rm_face *f = rm_face_new(mb->hdr.rm);
    if (!f || attach(mb, f)) {
      rm_unref(f);
      return D3DRMERR_BADALLOC;
    }
    rm_unref(f);
    for (k = 0; k < c; k++) {
      if (rm_face_grow(f))
        return D3DRMERR_BADALLOC;
      f->vi[f->n] = (int)data[i++];
      f->ni[f->n] = -1;
      f->n++;
    }
    n++;
  }
  if (count)
    *count = n;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::AddTriangles: triangles of vertices of a
 * D3DRMFVF format (a list, a strip or a fan). */
HRESULT rm_mb_AddTriangles(rm_mb *mb, DWORD flags, DWORD format, DWORD count, LPVOID data) {
  const D3DVALUE *p = (const D3DVALUE *)data;
  int v0 = mb->nverts, n0 = mb->nnorms, has_n = (format & D3DRMFVF_NORMAL) != 0;
  int has_t = (format & D3DRMFVF_TEXTURECOORDS) != 0, has_c = (format & D3DRMFVF_COLOR) != 0;
  DWORD i;
  (void)flags;
  if (!data || count < 3)
    return D3DRMERR_BADVALUE;
  if (need_verts(mb, (int)count) || (has_n && need_norms(mb, (int)count)))
    return D3DRMERR_BADALLOC;
  for (i = 0; i < count; i++) {
    int v = rm_mb_AddVertex(mb, p[0], p[1], p[2]);
    p += 3;
    if (has_n) {
      rm_mb_AddNormal(mb, p[0], p[1], p[2]);
      p += 3;
    }
    if (has_c) {
      D3DCOLOR c;
      memcpy(&c, p, sizeof(c));
      mb->verts[v].color = c;
      p++;
    }
    if (has_t) {
      mb->verts[v].u = p[0];
      mb->verts[v].v = p[1];
      p += 2;
    }
  }
  for (i = 0; i + 2 < count;) {
    int a, b, c;
    rm_face *f;
    if (flags & D3DRMVERTEX_STRIP) {
      a = (int)i;
      b = (int)(i & 1 ? i + 2 : i + 1);
      c = (int)(i & 1 ? i + 1 : i + 2);
      i++;
    } else if (flags & D3DRMVERTEX_FAN) {
      a = 0;
      b = (int)i + 1;
      c = (int)i + 2;
      i++;
    } else {
      a = (int)i;
      b = (int)i + 1;
      c = (int)i + 2;
      i += 3;
    }
    f = rm_face_new(mb->hdr.rm);
    /* The first growth gives room for 4 vertices. */
    if (!f || attach(mb, f) || rm_face_grow(f)) {
      rm_unref(f);
      return D3DRMERR_BADALLOC;
    }
    rm_unref(f);
    f->vi[0] = v0 + a;
    f->vi[1] = v0 + b;
    f->vi[2] = v0 + c;
    f->ni[0] = has_n ? n0 + a : -1;
    f->ni[1] = has_n ? n0 + b : -1;
    f->ni[2] = has_n ? n0 + c : -1;
    f->n = 3;
  }
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder2::CreateFace: a new empty face of the mesh
 * builder. */
HRESULT rm_mb_CreateFace(rm_mb *mb, rm_face **out) {
  rm_face *f = rm_face_new(mb->hdr.rm);
  if (!f)
    return D3DRMERR_BADALLOC;
  if (attach(mb, f)) {
    rm_unref(f);
    return D3DRMERR_BADALLOC;
  }
  *out = f;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::DeleteFace. */
HRESULT rm_mb_DeleteFace(rm_mb *mb, rm_face *f) {
  int i = rm_list_find(&mb->faces, f);
  if (i < 0)
    return D3DRMERR_BADVALUE;
  rm_face_detach(f);
  rm_list_remove(&mb->faces, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetFaceCount. */
int rm_mb_GetFaceCount(rm_mb *mb) {
  return mb->faces.n;
}

/* IDirect3DRMMeshBuilder2::GetFace. */
HRESULT rm_mb_GetFace(rm_mb *mb, DWORD i, rm_face **out) {
  if (i >= (DWORD)mb->faces.n)
    return D3DRMERR_BADVALUE;
  *out = (rm_face *)mb->faces.v[i];
  rm_ref(*out);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetFaces. */
HRESULT rm_mb_GetFaces(rm_mb *mb, rm_array **out) {
  *out = rm_array_new(RM_ARR_FACE, &mb->faces);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRMMeshBuilder::GetVertices: the vertices, the normals and the
 * face data. A NULL array gives only its size. */
HRESULT rm_mb_GetVertices(rm_mb *mb, DWORD FAR *nv, D3DVECTOR FAR *verts, DWORD FAR *nn,
                          D3DVECTOR FAR *norms, DWORD FAR *size, DWORD FAR *data) {
  int i, j, pairs = mb->nnorms > 0;
  DWORD need = 1, k = 0;
  if (nv) {
    if (verts) {
      if (*nv < (DWORD)mb->nverts)
        return D3DRMERR_BADVALUE;
      for (i = 0; i < mb->nverts; i++)
        verts[i] = mb->verts[i].p;
    }
    *nv = (DWORD)mb->nverts;
  }
  if (nn) {
    if (norms) {
      if (*nn < (DWORD)mb->nnorms)
        return D3DRMERR_BADVALUE;
      memcpy(norms, mb->norms, (size_t)mb->nnorms * sizeof(*norms));
    }
    *nn = (DWORD)mb->nnorms;
  }
  for (i = 0; i < mb->faces.n; i++)
    need += 1 + (DWORD)((rm_face *)mb->faces.v[i])->n * (pairs ? 2 : 1);
  if (size) {
    if (data) {
      if (*size < need)
        return D3DRMERR_BADVALUE;
      for (i = 0; i < mb->faces.n; i++) {
        rm_face *f = (rm_face *)mb->faces.v[i];
        data[k++] = (DWORD)f->n;
        for (j = 0; j < f->n; j++) {
          data[k++] = (DWORD)f->vi[j];
          if (pairs)
            data[k++] = f->ni[j] >= 0 ? (DWORD)f->ni[j] : 0;
        }
      }
      data[k] = 0;
    }
    *size = need;
  }
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetGeometry: the same as GetVertices of the
 * first version. */
HRESULT rm_mb_GetGeometry(rm_mb *mb, DWORD FAR *nv, D3DVECTOR FAR *verts, DWORD FAR *nn,
                          D3DVECTOR FAR *norms, DWORD FAR *size, DWORD FAR *data) {
  return rm_mb_GetVertices(mb, nv, verts, nn, norms, size, data);
}

/* ---- Normals ---- */

/* Gives the angle limit of a crease as a cosine (-2: no limit). */
static D3DVALUE crease_cos(D3DVALUE crease, DWORD flags) {
  return (flags & D3DRMGENERATENORMALS_USECREASEANGLE) ? (D3DVALUE)cos(crease) : -2.0f;
}

/* IDirect3DRMMeshBuilder2::GenerateNormals: a normal for each corner of
 * each face, from the faces at the vertex whose normals are in the
 * crease angle. */
HRESULT rm_mb_GenerateNormals2(rm_mb *mb, D3DVALUE crease, DWORD flags) {
  D3DVECTOR *fn;
  D3DVALUE lim = crease_cos(crease, flags);
  int i, j, k, l, total = 0;
  if (mb->faces.n == 0)
    return D3DRM_OK;
  fn = (D3DVECTOR *)malloc((size_t)mb->faces.n * sizeof(*fn));
  if (!fn)
    return D3DRMERR_BADALLOC;
  for (i = 0; i < mb->faces.n; i++) {
    fn[i] = rm_face_normal((rm_face *)mb->faces.v[i]);
    total += ((rm_face *)mb->faces.v[i])->n;
  }
  mb->nnorms = 0;
  if (need_norms(mb, lim < -1.5f ? mb->nverts : total)) {
    free(fn);
    return D3DRMERR_BADALLOC;
  }
  if (lim < -1.5f) {
    /* One normal for each vertex: the mean of the faces at the vertex. */
    for (i = 0; i < mb->nverts; i++)
      mb->norms[i] = rm_vec(0.0f, 0.0f, 0.0f);
    mb->nnorms = mb->nverts;
    for (i = 0; i < mb->faces.n; i++) {
      rm_face *f = (rm_face *)mb->faces.v[i];
      for (j = 0; j < f->n; j++) {
        D3DVECTOR *n = &mb->norms[f->vi[j]];
        n->x += fn[i].x;
        n->y += fn[i].y;
        n->z += fn[i].z;
        f->ni[j] = f->vi[j];
      }
    }
    for (i = 0; i < mb->nnorms; i++)
      mb->norms[i] = rm_norm(mb->norms[i]);
  } else {
    for (i = 0; i < mb->faces.n; i++) {
      rm_face *f = (rm_face *)mb->faces.v[i];
      for (j = 0; j < f->n; j++) {
        D3DVECTOR s = rm_vec(0.0f, 0.0f, 0.0f);
        for (k = 0; k < mb->faces.n; k++) {
          rm_face *g = (rm_face *)mb->faces.v[k];
          if (rm_dot(&fn[i], &fn[k]) < lim)
            continue;
          for (l = 0; l < g->n; l++)
            if (g->vi[l] == f->vi[j]) {
              s.x += fn[k].x;
              s.y += fn[k].y;
              s.z += fn[k].z;
              break;
            }
        }
        mb->norms[mb->nnorms] = rm_norm(s);
        f->ni[j] = mb->nnorms++;
      }
    }
  }
  free(fn);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GenerateNormals. */
HRESULT rm_mb_GenerateNormals(rm_mb *mb) {
  return rm_mb_GenerateNormals2(mb, 0.0f, 0);
}

/* ---- Colors, materials and textures ---- */

/* IDirect3DRMMeshBuilder::SetColor: of all faces and vertices. */
HRESULT rm_mb_SetColor(rm_mb *mb, D3DCOLOR c) {
  int i;
  for (i = 0; i < mb->faces.n; i++)
    ((rm_face *)mb->faces.v[i])->color = c;
  for (i = 0; i < mb->nverts; i++)
    mb->verts[i].color = c;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetColorRGB. */
HRESULT rm_mb_SetColorRGB(rm_mb *mb, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return rm_mb_SetColor(mb, D3DRMCreateColorRGB(r, g, b));
}

/* IDirect3DRMMeshBuilder::SetVertexColor. */
HRESULT rm_mb_SetVertexColor(rm_mb *mb, DWORD i, D3DCOLOR c) {
  if (i >= (DWORD)mb->nverts)
    return D3DRMERR_BADVALUE;
  mb->verts[i].color = c;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetVertexColorRGB. */
HRESULT rm_mb_SetVertexColorRGB(rm_mb *mb, DWORD i, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return rm_mb_SetVertexColor(mb, i, D3DRMCreateColorRGB(r, g, b));
}

/* IDirect3DRMMeshBuilder::GetVertexColor. */
D3DCOLOR rm_mb_GetVertexColor(rm_mb *mb, DWORD i) {
  return i < (DWORD)mb->nverts ? mb->verts[i].color : 0;
}

/* IDirect3DRMMeshBuilder::SetColorSource. */
HRESULT rm_mb_SetColorSource(rm_mb *mb, D3DRMCOLORSOURCE s) {
  if ((unsigned)s > D3DRMCOLOR_FROMVERTEX)
    return D3DRMERR_BADVALUE;
  mb->colsrc = s;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetColorSource. */
D3DRMCOLORSOURCE rm_mb_GetColorSource(rm_mb *mb) {
  return mb->colsrc;
}

/* IDirect3DRMMeshBuilder::SetMaterial: of all faces. */
HRESULT rm_mb_SetMaterial(rm_mb *mb, rm_mat *m) {
  int i;
  for (i = 0; i < mb->faces.n; i++)
    rm_face_SetMaterial((rm_face *)mb->faces.v[i], m);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetTexture: of all faces. */
HRESULT rm_mb_SetTexture(rm_mb *mb, rm_tex *t) {
  int i;
  for (i = 0; i < mb->faces.n; i++)
    rm_face_SetTexture((rm_face *)mb->faces.v[i], t);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetTextureTopology: of all faces. */
HRESULT rm_mb_SetTextureTopology(rm_mb *mb, BOOL u, BOOL v) {
  int i;
  for (i = 0; i < mb->faces.n; i++)
    rm_face_SetTextureTopology((rm_face *)mb->faces.v[i], u, v);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetTextureCoordinates: of vertex i. */
HRESULT rm_mb_SetTextureCoordinates(rm_mb *mb, DWORD i, D3DVALUE u, D3DVALUE v) {
  if (i >= (DWORD)mb->nverts)
    return D3DRMERR_BADVALUE;
  mb->verts[i].u = u;
  mb->verts[i].v = v;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetTextureCoordinates. */
HRESULT rm_mb_GetTextureCoordinates(rm_mb *mb, DWORD i, D3DVALUE FAR *u, D3DVALUE FAR *v) {
  if (i >= (DWORD)mb->nverts || !u || !v)
    return D3DRMERR_BADVALUE;
  *u = mb->verts[i].u;
  *v = mb->verts[i].v;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::SetQuality. */
HRESULT rm_mb_SetQuality(rm_mb *mb, D3DRMRENDERQUALITY q) {
  mb->quality = q;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetQuality. */
D3DRMRENDERQUALITY rm_mb_GetQuality(rm_mb *mb) {
  return mb->quality;
}

/* IDirect3DRMMeshBuilder::SetPerspective. */
HRESULT rm_mb_SetPerspective(rm_mb *mb, BOOL on) {
  mb->persp = on;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::GetPerspective. */
BOOL rm_mb_GetPerspective(rm_mb *mb) {
  return mb->persp;
}

/* IDirect3DRMMeshBuilder3::Enable. */
HRESULT rm_mb_Enable(rm_mb *mb, DWORD flags) {
  mb->enable = flags;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetEnable. */
HRESULT rm_mb_GetEnable(rm_mb *mb, DWORD FAR *flags) {
  if (!flags)
    return D3DRMERR_BADVALUE;
  *flags = mb->enable;
  return D3DRM_OK;
}

/* ---- Geometry changes ---- */

/* IDirect3DRMMeshBuilder::Scale. */
HRESULT rm_mb_Scale(rm_mb *mb, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  int i;
  for (i = 0; i < mb->nverts; i++) {
    mb->verts[i].p.x *= x;
    mb->verts[i].p.y *= y;
    mb->verts[i].p.z *= z;
  }
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::Translate. */
HRESULT rm_mb_Translate(rm_mb *mb, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  int i;
  for (i = 0; i < mb->nverts; i++) {
    mb->verts[i].p.x += x;
    mb->verts[i].p.y += y;
    mb->verts[i].p.z += z;
  }
  return D3DRM_OK;
}

/* Gives the box of a mesh builder. Gives 0 when it has no vertices. */
int rm_mb_box(rm_mb *mb, D3DRMBOX *box) {
  int i;
  if (mb->nverts == 0)
    return 0;
  box->min = box->max = mb->verts[0].p;
  for (i = 1; i < mb->nverts; i++) {
    D3DVECTOR p = mb->verts[i].p;
    box->min.x = p.x < box->min.x ? p.x : box->min.x;
    box->min.y = p.y < box->min.y ? p.y : box->min.y;
    box->min.z = p.z < box->min.z ? p.z : box->min.z;
    box->max.x = p.x > box->max.x ? p.x : box->max.x;
    box->max.y = p.y > box->max.y ? p.y : box->max.y;
    box->max.z = p.z > box->max.z ? p.z : box->max.z;
  }
  return 1;
}

/* IDirect3DRMMeshBuilder::GetBox. */
HRESULT rm_mb_GetBox(rm_mb *mb, LPD3DRMBOX box) {
  if (!box)
    return D3DRMERR_BADVALUE;
  if (!rm_mb_box(mb, box))
    return D3DRMERR_BOXNOTSET;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::Empty (version 3): removes all. */
HRESULT rm_mb_Empty(rm_mb *mb, DWORD flags) {
  int i;
  (void)flags;
  for (i = 0; i < mb->faces.n; i++)
    rm_face_detach((rm_face *)mb->faces.v[i]);
  rm_list_clear(&mb->faces, 1);
  mb->nverts = 0;
  mb->nnorms = 0;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::Optimize: the library has no optimization. */
HRESULT rm_mb_Optimize(rm_mb *mb, DWORD flags) {
  (void)mb;
  (void)flags;
  return D3DRM_OK;
}

/* Adds a copy of the vertices, normals and faces of a mesh builder. */
static HRESULT add_copy(rm_mb *mb, rm_mb *src) {
  int v0 = mb->nverts, n0 = mb->nnorms, i, j;
  if (src == mb)
    return D3DRMERR_BADVALUE;
  if (need_verts(mb, src->nverts) || need_norms(mb, src->nnorms))
    return D3DRMERR_BADALLOC;
  memcpy(&mb->verts[v0], src->verts, (size_t)src->nverts * sizeof(*src->verts));
  memcpy(&mb->norms[n0], src->norms, (size_t)src->nnorms * sizeof(*src->norms));
  mb->nverts += src->nverts;
  mb->nnorms += src->nnorms;
  for (i = 0; i < src->faces.n; i++) {
    rm_face *s = (rm_face *)src->faces.v[i], *f = rm_face_new(mb->hdr.rm);
    if (!f || attach(mb, f)) {
      rm_unref(f);
      return D3DRMERR_BADALLOC;
    }
    rm_unref(f);
    for (j = 0; j < s->n; j++) {
      if (rm_face_grow(f))
        return D3DRMERR_BADALLOC;
      f->vi[j] = v0 + s->vi[j];
      f->ni[j] = s->ni[j] >= 0 ? n0 + s->ni[j] : -1;
      f->n++;
    }
    f->color = s->color;
    f->wrap_u = s->wrap_u;
    f->wrap_v = s->wrap_v;
    rm_assign(&f->material, s->material);
    rm_assign(&f->texture, s->texture);
  }
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder::AddMeshBuilder. */
HRESULT rm_mb_AddMeshBuilder(rm_mb *mb, rm_mb *src) {
  if (!src)
    return D3DRMERR_BADOBJECT;
  return add_copy(mb, src);
}

/* IDirect3DRMMeshBuilder3::AddMeshBuilder, with flags. */
HRESULT rm_mb_AddMeshBuilder3(rm_mb *mb, rm_mb *src, DWORD flags) {
  (void)flags;
  return rm_mb_AddMeshBuilder(mb, src);
}

/* IDirect3DRMMeshBuilder::AddMesh: adds the groups of a mesh as faces. */
HRESULT rm_mb_AddMesh(rm_mb *mb, rm_mesh *m) {
  unsigned g, i, k;
  if (!m)
    return D3DRMERR_BADOBJECT;
  for (g = 0; g < m->ngroups; g++) {
    rm_group *gr = &m->groups[g];
    int v0 = mb->nverts, n0 = mb->nnorms;
    if (need_verts(mb, (int)gr->nverts) || need_norms(mb, (int)gr->nverts))
      return D3DRMERR_BADALLOC;
    for (i = 0; i < gr->nverts; i++) {
      int v = rm_mb_AddVertex(mb, gr->verts[i].position.x, gr->verts[i].position.y,
                              gr->verts[i].position.z);
      mb->verts[v].u = gr->verts[i].tu;
      mb->verts[v].v = gr->verts[i].tv;
      mb->verts[v].color = gr->verts[i].color;
      rm_mb_AddNormal(mb, gr->verts[i].normal.x, gr->verts[i].normal.y, gr->verts[i].normal.z);
    }
    for (i = 0; i < gr->nidx;) {
      unsigned c = gr->idx[i++];
      rm_face *f = rm_face_new(mb->hdr.rm);
      if (!f || attach(mb, f)) {
        rm_unref(f);
        return D3DRMERR_BADALLOC;
      }
      rm_unref(f);
      for (k = 0; k < c && i < gr->nidx; k++, i++) {
        if (rm_face_grow(f))
          return D3DRMERR_BADALLOC;
        f->vi[f->n] = v0 + (int)gr->idx[i];
        f->ni[f->n] = n0 + (int)gr->idx[i];
        f->n++;
      }
      f->color = gr->color;
      f->wrap_u = (gr->mapping & D3DRMMAP_WRAPU) != 0;
      f->wrap_v = (gr->mapping & D3DRMMAP_WRAPV) != 0;
      rm_assign(&f->material, gr->material);
      rm_assign(&f->texture, gr->texture);
    }
  }
  return D3DRM_OK;
}

/* Adds the visuals of a frame and of its children, with their
 * transforms, to a mesh builder. */
static HRESULT add_frame(rm_mb *mb, rm_frame *f, D3DRMMATRIX4D m, int depth) {
  int i, j;
  HRESULT hr = D3DRM_OK;
  if (depth > 64)
    return D3DRM_OK;
  for (i = 0; i < f->visuals.n && hr == D3DRM_OK; i++) {
    rm_obj *v = f->visuals.v[i];
    int v0 = mb->nverts, n0 = mb->nnorms;
    if (v->kind == RM_KIND_MB)
      hr = add_copy(mb, (rm_mb *)v);
    else if (v->kind == RM_KIND_MESH)
      hr = rm_mb_AddMesh(mb, (rm_mesh *)v);
    else
      continue;
    for (j = v0; j < mb->nverts; j++)
      mb->verts[j].p = rm_xform(m, &mb->verts[j].p);
    for (j = n0; j < mb->nnorms; j++)
      mb->norms[j] = rm_norm(rm_xdir(m, &mb->norms[j]));
  }
  for (i = 0; i < f->children.n && hr == D3DRM_OK; i++) {
    rm_frame *c = (rm_frame *)f->children.v[i];
    D3DRMMATRIX4D cm;
    rm_mul(cm, c->m, m);
    hr = add_frame(mb, c, cm, depth + 1);
  }
  return hr;
}

/* IDirect3DRMMeshBuilder::AddFrame: adds the visuals of a frame
 * hierarchy, in the frame. */
HRESULT rm_mb_AddFrame(rm_mb *mb, rm_frame *f) {
  D3DRMMATRIX4D m;
  if (!f)
    return D3DRMERR_BADOBJECT;
  rm_identity(m);
  return add_frame(mb, f, m, 0);
}

/* IDirect3DRMMeshBuilder::CreateMesh: a mesh of the faces. */
HRESULT rm_mb_CreateMesh(rm_mb *mb, rm_mesh **out) {
  rm_mesh *m = rm_mesh_new(mb->hdr.rm);
  if (!m)
    return D3DRMERR_BADALLOC;
  if (rm_mb_groups(mb, 0, &m->groups, &m->ngroups)) {
    rm_unref(m);
    return D3DRMERR_BADALLOC;
  }
  *out = m;
  return D3DRM_OK;
}

/* Gives 1 when a face can go into a group. */
static int same_group(const rm_group *g, const rm_face *f) {
  D3DRMMAPPING map = (f->wrap_u ? D3DRMMAP_WRAPU : 0) | (f->wrap_v ? D3DRMMAP_WRAPV : 0);
  return g->material == f->material && g->texture == f->texture && g->mapping == map;
}

/* Makes groups of the faces of a mesh builder. */
int rm_mb_groups(rm_mb *mb, int flat, rm_group **out, unsigned *n) {
  rm_group *gs = NULL;
  unsigned ng = 0, g;
  int i, j;
  char *done = (char *)calloc((size_t)mb->faces.n + 1, 1);
  if (!done)
    return -1;
  for (i = 0; i < mb->faces.n; i++) {
    rm_face *f0 = (rm_face *)mb->faces.v[i];
    rm_group *gr, *ngs;
    unsigned nv = 0, ni = 0;
    if (done[i])
      continue;
    ngs = (rm_group *)realloc(gs, (ng + 1) * sizeof(*gs));
    if (!ngs)
      goto fail;
    gs = ngs;
    gr = &gs[ng++];
    memset(gr, 0, sizeof(*gr));
    gr->material = f0->material;
    gr->texture = f0->texture;
    rm_ref(gr->material);
    rm_ref(gr->texture);
    gr->mapping = (f0->wrap_u ? D3DRMMAP_WRAPU : 0) | (f0->wrap_v ? D3DRMMAP_WRAPV : 0);
    gr->color = f0->color;
    gr->quality = mb->quality;
    for (j = i; j < mb->faces.n; j++) {
      rm_face *f = (rm_face *)mb->faces.v[j];
      if (!done[j] && same_group(gr, f) && f->n >= 3) {
        nv += (unsigned)f->n;
        ni += 1 + (unsigned)f->n;
      }
    }
    gr->verts = (D3DRMVERTEX *)malloc((nv ? nv : 1) * sizeof(D3DRMVERTEX));
    gr->idx = (unsigned *)malloc((ni ? ni : 1) * sizeof(unsigned));
    if (!gr->verts || !gr->idx)
      goto fail;
    for (j = i; j < mb->faces.n; j++) {
      rm_face *f = (rm_face *)mb->faces.v[j];
      D3DVECTOR fn;
      int k;
      if (done[j] || !same_group(gr, f))
        continue;
      done[j] = 1;
      if (f->n < 3)
        continue;
      fn = rm_face_normal(f);
      gr->idx[gr->nidx++] = (unsigned)f->n;
      for (k = 0; k < f->n; k++) {
        D3DRMVERTEX *v = &gr->verts[gr->nverts];
        const rm_vertex *src = &mb->verts[f->vi[k]];
        v->position = src->p;
        v->normal = flat ? fn : rm_face_vnormal(f, k);
        v->tu = src->u;
        v->tv = src->v;
        v->color = mb->colsrc == D3DRMCOLOR_FROMVERTEX ? src->color : f->color;
        gr->idx[gr->nidx++] = gr->nverts++;
      }
      gr->nfaces++;
    }
  }
  free(done);
  for (g = 0; g < ng; g++)
    if (gs[g].nfaces == 0)
      gs[g].nidx = 0;
  *out = gs;
  *n = ng;
  return 0;
fail:
  free(done);
  rm_groups_free(gs, ng);
  return -1;
}

/* ---- Sub-meshes ---- */

/* IDirect3DRMMeshBuilder3::CreateSubMesh. */
HRESULT rm_mb_CreateSubMesh(rm_mb *mb, LPUNKNOWN FAR *out) {
  rm_mb *s;
  if (!out)
    return D3DRMERR_BADVALUE;
  s = rm_mb_new(mb->hdr.rm);
  if (!s)
    return D3DRMERR_BADALLOC;
  if (rm_list_add(&mb->subs, s, 1)) {
    rm_unref(s);
    return D3DRMERR_BADALLOC;
  }
  s->parent = mb;
  *out = (LPUNKNOWN)(void *)&s->if3;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::DeleteSubMesh. */
HRESULT rm_mb_DeleteSubMesh(rm_mb *mb, LPUNKNOWN sub) {
  rm_mb *s = (rm_mb *)rm_from(sub, RM_KIND_MB);
  int i = s ? rm_list_find(&mb->subs, s) : -1;
  if (i < 0)
    return D3DRMERR_BADVALUE;
  s->parent = NULL;
  rm_list_remove(&mb->subs, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetSubMeshes. */
HRESULT rm_mb_GetSubMeshes(rm_mb *mb, LPDWORD count, LPUNKNOWN FAR *out) {
  int i;
  if (!count)
    return D3DRMERR_BADVALUE;
  if (out) {
    if (*count < (DWORD)mb->subs.n)
      return D3DRMERR_BADVALUE;
    for (i = 0; i < mb->subs.n; i++) {
      rm_mb *s = (rm_mb *)mb->subs.v[i];
      s->hdr.refs++;
      out[i] = (LPUNKNOWN)(void *)&s->if3;
    }
  }
  *count = (DWORD)mb->subs.n;
  return D3DRM_OK;
}

/* IDirect3DRMMeshBuilder3::GetParentMesh. */
HRESULT rm_mb_GetParentMesh(rm_mb *mb, DWORD flags, LPUNKNOWN FAR *out) {
  rm_mb *p = mb->parent;
  if (!out)
    return D3DRMERR_BADVALUE;
  if (p && (flags & D3DRMMESHBUILDER_ROOTMESH))
    while (p->parent)
      p = p->parent;
  *out = p ? (LPUNKNOWN)(void *)&p->if3 : NULL;
  rm_ref(p);
  return D3DRM_OK;
}

/* ---- Files: a later part ---- */

/* IDirect3DRMMeshBuilder::Load: .x files come in a later part. */
HRESULT rm_mb_Load(rm_mb *mb, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                   D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) {
  (void)mb;
  (void)src;
  (void)name;
  (void)opt;
  (void)cb;
  (void)arg;
  return E_NOTIMPL;
}

/* IDirect3DRMMeshBuilder3::Load: .x files come in a later part. */
HRESULT rm_mb_Load3(rm_mb *mb, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                    D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) {
  (void)cb;
  return rm_mb_Load(mb, src, name, opt, NULL, arg);
}

/* IDirect3DRMMeshBuilder::Save: .x files come in a later part. */
HRESULT rm_mb_Save(rm_mb *mb, LPCSTR name, D3DRMXOFFORMAT fmt, D3DRMSAVEOPTIONS opt) {
  (void)mb;
  (void)name;
  (void)fmt;
  (void)opt;
  return E_NOTIMPL;
}
