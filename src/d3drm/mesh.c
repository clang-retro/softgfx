/* mesh.c - the meshes of retained mode: groups of faces that share a
 * color, a material and a texture.
 *
 * The face data of AddGroup has, for each face, the vertex indices.
 * When the vertex count of each face (vpf) is 0, each face starts with
 * its vertex count. A group keeps its faces as a count and then the
 * indices for each face.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases an array of groups. */
void rm_groups_free(rm_group *g, unsigned n) {
  unsigned i;
  for (i = 0; i < n; i++) {
    free(g[i].verts);
    free(g[i].idx);
    rm_unref(g[i].material);
    rm_unref(g[i].texture);
  }
  free(g);
}

/* Releases the groups of a mesh. */
void rm_mesh_clear(rm_mesh *m) {
  rm_groups_free(m->groups, m->ngroups);
  m->groups = NULL;
  m->ngroups = 0;
}

/* Releases the contents of a mesh. */
static void mesh_free(rm_obj *o) {
  rm_mesh_clear((rm_mesh *)o);
}

/* Makes a mesh. */
rm_mesh *rm_mesh_new(rm_d3drm *rm) {
  return (rm_mesh *)rm_obj_new(rm, RM_KIND_MESH, sizeof(rm_mesh), offsetof(rm_mesh, if1), "Mesh",
                               mesh_free);
}

/* Gives a group of a mesh, or NULL. */
static rm_group *group(rm_mesh *m, D3DRMGROUPINDEX id) {
  if (id < 0 || (unsigned long)id >= m->ngroups)
    return NULL;
  return &m->groups[id];
}

/* IDirect3DRMMesh::AddGroup. */
HRESULT rm_mesh_AddGroup(rm_mesh *m, unsigned nv, unsigned nf, unsigned vpf,
                         unsigned FAR *data, D3DRMGROUPINDEX FAR *id) {
  rm_group *g, *ng;
  unsigned i, k, n = 0, at = 0;
  if (!data || !id || nv == 0 || nv > 65535)
    return D3DRMERR_BADVALUE;
  /* Check the face data and count its entries. */
  for (i = 0; i < nf; i++) {
    unsigned c = vpf ? vpf : data[at++];
    for (k = 0; k < c; k++)
      if (data[at++] >= nv)
        return D3DRMERR_BADVALUE;
    n += 1 + c;
  }
  ng = (rm_group *)realloc(m->groups, (m->ngroups + 1) * sizeof(*ng));
  if (!ng)
    return D3DRMERR_BADALLOC;
  m->groups = ng;
  g = &ng[m->ngroups];
  memset(g, 0, sizeof(*g));
  g->verts = (D3DRMVERTEX *)calloc(nv, sizeof(D3DRMVERTEX));
  g->idx = (unsigned *)malloc((n ? n : 1) * sizeof(unsigned));
  if (!g->verts || !g->idx) {
    free(g->verts);
    free(g->idx);
    return D3DRMERR_BADALLOC;
  }
  g->nverts = nv;
  g->nfaces = nf;
  g->vpf = vpf;
  g->color = 0xFFFFFFFFUL;
  g->quality = D3DRMRENDER_GOURAUD;
  for (i = 0; i < nv; i++)
    g->verts[i].color = 0xFFFFFFFFUL;
  for (i = 0, at = 0; i < nf; i++) {
    unsigned c = vpf ? vpf : data[at++];
    g->idx[g->nidx++] = c;
    for (k = 0; k < c; k++)
      g->idx[g->nidx++] = data[at++];
  }
  *id = (D3DRMGROUPINDEX)m->ngroups++;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroup. A NULL data gives only the sizes. */
HRESULT rm_mesh_GetGroup(rm_mesh *m, D3DRMGROUPINDEX id, unsigned FAR *nv, unsigned FAR *nf,
                         unsigned FAR *vpf, DWORD FAR *size, unsigned FAR *data) {
  rm_group *g = group(m, id);
  unsigned i, k, at = 0, need;
  if (!g)
    return D3DRMERR_BADVALUE;
  if (nv)
    *nv = g->nverts;
  if (nf)
    *nf = g->nfaces;
  if (vpf)
    *vpf = g->vpf;
  need = g->vpf ? g->nidx - g->nfaces : g->nidx;
  if (size) {
    if (data) {
      if (*size < need)
        return D3DRMERR_BADVALUE;
      for (i = 0; i < g->nidx;) {
        unsigned c = g->idx[i++];
        if (!g->vpf)
          data[at++] = c;
        for (k = 0; k < c; k++)
          data[at++] = g->idx[i++];
      }
    }
    *size = need;
  }
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroupCount. */
unsigned rm_mesh_GetGroupCount(rm_mesh *m) {
  return m->ngroups;
}

/* IDirect3DRMMesh::SetVertices: count vertices of a group from index
 * start. */
HRESULT rm_mesh_SetVertices(rm_mesh *m, D3DRMGROUPINDEX id, unsigned start, unsigned count,
                            D3DRMVERTEX FAR *v) {
  rm_group *g = group(m, id);
  if (!g || !v || start + count > g->nverts || start + count < start)
    return D3DRMERR_BADVALUE;
  memcpy(&g->verts[start], v, count * sizeof(*v));
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetVertices. */
HRESULT rm_mesh_GetVertices(rm_mesh *m, D3DRMGROUPINDEX id, DWORD start, DWORD count,
                            D3DRMVERTEX FAR *v) {
  rm_group *g = group(m, id);
  if (!g || !v || start + count > g->nverts || start + count < start)
    return D3DRMERR_BADVALUE;
  memcpy(v, &g->verts[start], count * sizeof(*v));
  return D3DRM_OK;
}

/* IDirect3DRMMesh::SetGroupColor: also the color of its vertices. */
HRESULT rm_mesh_SetGroupColor(rm_mesh *m, D3DRMGROUPINDEX id, D3DCOLOR c) {
  rm_group *g = group(m, id);
  unsigned i;
  if (!g)
    return D3DRMERR_BADVALUE;
  g->color = c;
  for (i = 0; i < g->nverts; i++)
    g->verts[i].color = c;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::SetGroupColorRGB. */
HRESULT rm_mesh_SetGroupColorRGB(rm_mesh *m, D3DRMGROUPINDEX id, D3DVALUE r, D3DVALUE g,
                                 D3DVALUE b) {
  return rm_mesh_SetGroupColor(m, id, D3DRMCreateColorRGB(r, g, b));
}

/* IDirect3DRMMesh::GetGroupColor. */
D3DCOLOR rm_mesh_GetGroupColor(rm_mesh *m, D3DRMGROUPINDEX id) {
  rm_group *g = group(m, id);
  return g ? g->color : 0;
}

/* IDirect3DRMMesh::SetGroupMapping. */
HRESULT rm_mesh_SetGroupMapping(rm_mesh *m, D3DRMGROUPINDEX id, D3DRMMAPPING map) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  g->mapping = map;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroupMapping. */
D3DRMMAPPING rm_mesh_GetGroupMapping(rm_mesh *m, D3DRMGROUPINDEX id) {
  rm_group *g = group(m, id);
  return g ? g->mapping : 0;
}

/* IDirect3DRMMesh::SetGroupQuality. */
HRESULT rm_mesh_SetGroupQuality(rm_mesh *m, D3DRMGROUPINDEX id, D3DRMRENDERQUALITY q) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  g->quality = q;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroupQuality. */
D3DRMRENDERQUALITY rm_mesh_GetGroupQuality(rm_mesh *m, D3DRMGROUPINDEX id) {
  rm_group *g = group(m, id);
  return g ? g->quality : 0;
}

/* IDirect3DRMMesh::SetGroupMaterial. */
HRESULT rm_mesh_SetGroupMaterial(rm_mesh *m, D3DRMGROUPINDEX id, rm_mat *mat) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  rm_assign(&g->material, mat);
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroupMaterial. */
HRESULT rm_mesh_GetGroupMaterial(rm_mesh *m, D3DRMGROUPINDEX id, rm_mat **out) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  rm_ref(g->material);
  *out = g->material;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::SetGroupTexture. */
HRESULT rm_mesh_SetGroupTexture(rm_mesh *m, D3DRMGROUPINDEX id, rm_tex *t) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  rm_assign(&g->texture, t);
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetGroupTexture. */
HRESULT rm_mesh_GetGroupTexture(rm_mesh *m, D3DRMGROUPINDEX id, rm_tex **out) {
  rm_group *g = group(m, id);
  if (!g)
    return D3DRMERR_BADVALUE;
  rm_ref(g->texture);
  *out = g->texture;
  return D3DRM_OK;
}

/* IDirect3DRMMesh::GetBox. */
HRESULT rm_mesh_GetBox(rm_mesh *m, LPD3DRMBOX box) {
  unsigned g, i;
  int have = 0;
  if (!box)
    return D3DRMERR_BADVALUE;
  for (g = 0; g < m->ngroups; g++)
    for (i = 0; i < m->groups[g].nverts; i++) {
      D3DVECTOR p = m->groups[g].verts[i].position;
      if (!have) {
        box->min = box->max = p;
        have = 1;
        continue;
      }
      box->min.x = p.x < box->min.x ? p.x : box->min.x;
      box->min.y = p.y < box->min.y ? p.y : box->min.y;
      box->min.z = p.z < box->min.z ? p.z : box->min.z;
      box->max.x = p.x > box->max.x ? p.x : box->max.x;
      box->max.y = p.y > box->max.y ? p.y : box->max.y;
      box->max.z = p.z > box->max.z ? p.z : box->max.z;
    }
  return have ? D3DRM_OK : D3DRMERR_BOXNOTSET;
}

/* IDirect3DRMMesh::Scale. */
HRESULT rm_mesh_Scale(rm_mesh *m, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  unsigned g, i;
  for (g = 0; g < m->ngroups; g++)
    for (i = 0; i < m->groups[g].nverts; i++) {
      m->groups[g].verts[i].position.x *= x;
      m->groups[g].verts[i].position.y *= y;
      m->groups[g].verts[i].position.z *= z;
    }
  return D3DRM_OK;
}

/* IDirect3DRMMesh::Translate. */
HRESULT rm_mesh_Translate(rm_mesh *m, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  unsigned g, i;
  for (g = 0; g < m->ngroups; g++)
    for (i = 0; i < m->groups[g].nverts; i++) {
      m->groups[g].verts[i].position.x += x;
      m->groups[g].verts[i].position.y += y;
      m->groups[g].verts[i].position.z += z;
    }
  return D3DRM_OK;
}
