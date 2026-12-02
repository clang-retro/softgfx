/* viewport.c - the IDirect3DViewport2, IDirect3DLight and
 * IDirect3DMaterial2 interfaces of softgfx.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives the object of an interface pointer. */
#define VP(p) ((d3d_viewport *)(void *)(p))
#define LIGHT(p) ((d3d_light *)(void *)(p))
#define MAT(p) ((d3d_material *)(void *)(p))

/* ---- Materials ---- */

/* The material handles: handle h is entry h - 1. */
static d3d_material **mat_handles;
static DWORD mat_count;

/* Gives the material of a handle, or NULL. */
d3d_material *d3d_material_get(D3DMATERIALHANDLE h) {
  if (!h || h > mat_count)
    return NULL;
  return mat_handles[h - 1];
}

/* Gives a free material handle for m, or 0 when no memory is
 * available. */
static D3DMATERIALHANDLE mat_new_handle(d3d_material *m) {
  DWORD i;
  d3d_material **n;
  for (i = 0; i < mat_count; i++)
    if (!mat_handles[i]) {
      mat_handles[i] = m;
      return i + 1;
    }
  n = (d3d_material **)realloc(mat_handles, (size_t)(mat_count + 16) * sizeof(*n));
  if (!n)
    return 0;
  memset(n + mat_count, 0, 16 * sizeof(*n));
  mat_handles = n;
  mat_handles[mat_count] = m;
  mat_count += 16;
  return i + 1;
}

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE mat_QueryInterface(IDirect3DMaterial2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DMaterial2)) {
    MAT(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DMaterial)) {
    MAT(This)->ref++;
    *ppv = &MAT(This)->iface1;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DMaterial3)) {
    MAT(This)->ref++;
    *ppv = &MAT(This)->iface3;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE mat_AddRef(IDirect3DMaterial2 FAR *This) {
  return ++MAT(This)->ref;
}

/* Removes a reference. After the last one, frees the material and its
 * handle. */
static ULONG STDMETHODCALLTYPE mat_Release(IDirect3DMaterial2 FAR *This) {
  d3d_material *m = MAT(This);
  ULONG r = --m->ref;
  if (r)
    return r;
  if (m->handle && m->handle <= mat_count)
    mat_handles[m->handle - 1] = NULL;
  free(m);
  return 0;
}

/* Changes the material. */
static HRESULT STDMETHODCALLTYPE mat_SetMaterial(IDirect3DMaterial2 FAR *This, LPD3DMATERIAL d) {
  if (!d || d->dwSize < sizeof(D3DMATERIAL))
    return DDERR_INVALIDPARAMS;
  MAT(This)->m = *d;
  return D3D_OK;
}

/* Gives the material. */
static HRESULT STDMETHODCALLTYPE mat_GetMaterial(IDirect3DMaterial2 FAR *This, LPD3DMATERIAL d) {
  if (!d)
    return DDERR_INVALIDPARAMS;
  *d = MAT(This)->m;
  return D3D_OK;
}

/* Gives the handle of the material. All the devices use the same
 * handle. */
static HRESULT STDMETHODCALLTYPE mat_GetHandle(IDirect3DMaterial2 FAR *This, LPDIRECT3DDEVICE2 dev,
                                               LPD3DMATERIALHANDLE h) {
  d3d_material *m = MAT(This);
  (void)dev;
  if (!h)
    return DDERR_INVALIDPARAMS;
  if (!m->handle) {
    m->handle = mat_new_handle(m);
    if (!m->handle)
      return E_OUTOFMEMORY;
  }
  *h = m->handle;
  return D3D_OK;
}

const IDirect3DMaterial2Vtbl d3d_mat2_vtbl = {mat_QueryInterface, mat_AddRef,
                                                mat_Release,        mat_SetMaterial,
                                                mat_GetMaterial,    mat_GetHandle};

/* The methods of IDirect3DMaterial (DirectX 3). */

/* Gives the IDirect3DMaterial2 pointer of an IDirect3DMaterial pointer. */
#define M2(p) (&((d3d_material *)(void *)((char *)(p)-offsetof(d3d_material, iface1)))->iface)

/* Gives an interface of the object (the version 1 interface). */
static HRESULT STDMETHODCALLTYPE mat1_QueryInterface(IDirect3DMaterial FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return mat_QueryInterface(M2(This), riid, ppv);
}

/* Adds a reference to the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE mat1_AddRef(IDirect3DMaterial FAR *This) {
  return mat_AddRef(M2(This));
}

/* Removes a reference from the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE mat1_Release(IDirect3DMaterial FAR *This) {
  return mat_Release(M2(This));
}

/* The material is ready when it is made. */
static HRESULT STDMETHODCALLTYPE mat1_Initialize(IDirect3DMaterial FAR *This, LPDIRECT3D d3d) {
  (void)This;
  (void)d3d;
  return DDERR_ALREADYINITIALIZED;
}

/* IDirect3DMaterial::SetMaterial. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE mat1_SetMaterial(IDirect3DMaterial FAR *This, LPD3DMATERIAL d) {
  return mat_SetMaterial(M2(This), d);
}

/* IDirect3DMaterial::GetMaterial. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE mat1_GetMaterial(IDirect3DMaterial FAR *This, LPD3DMATERIAL d) {
  return mat_GetMaterial(M2(This), d);
}

/* Gives the handle of the material. The handle does not depend on the
 * device. */
static HRESULT STDMETHODCALLTYPE mat1_GetHandle(IDirect3DMaterial FAR *This, LPDIRECT3DDEVICE dev,
                                                LPD3DMATERIALHANDLE h) {
  (void)dev;
  return mat_GetHandle(M2(This), NULL, h);
}

/* Only for palettes of ramp devices: nothing to do. */
static HRESULT STDMETHODCALLTYPE mat1_Reserve(IDirect3DMaterial FAR *This) {
  (void)This;
  return D3D_OK;
}

/* Only for palettes of ramp devices: nothing to do. */
static HRESULT STDMETHODCALLTYPE mat1_Unreserve(IDirect3DMaterial FAR *This) {
  (void)This;
  return D3D_OK;
}

static const IDirect3DMaterialVtbl mat1_vtbl = {
    mat1_QueryInterface, mat1_AddRef,    mat1_Release,  mat1_Initialize, mat1_SetMaterial,
    mat1_GetMaterial,    mat1_GetHandle, mat1_Reserve,  mat1_Unreserve};

/* Makes a material. */
HRESULT d3d_material_create(LPDIRECT3DMATERIAL2 FAR *out) {
  d3d_material *m;
  if (!out)
    return DDERR_INVALIDPARAMS;
  m = (d3d_material *)calloc(1, sizeof(*m));
  if (!m)
    return E_OUTOFMEMORY;
  m->iface.lpVtbl = (void *)&d3d_mat2_vtbl; /* const in some headers only */
  m->iface3.lpVtbl = (void *)&d3d_mat3_vtbl;
  m->iface1.lpVtbl = (void *)&mat1_vtbl; /* const in some headers only */
  m->ref = 1;
  m->m.dwSize = sizeof(m->m);
  *out = &m->iface;
  return D3D_OK;
}

/* ---- Lights ---- */

static HRESULT STDMETHODCALLTYPE light_QueryInterface(IDirect3DLight FAR *This, REFIID riid,
                                                      LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DLight)) {
    LIGHT(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE light_AddRef(IDirect3DLight FAR *This) {
  return ++LIGHT(This)->ref;
}

/* Removes a reference. A viewport keeps a reference to each of its
 * lights, so a light is freed only when it has no viewport. */
static ULONG STDMETHODCALLTYPE light_Release(IDirect3DLight FAR *This) {
  d3d_light *l = LIGHT(This);
  ULONG r = --l->ref;
  if (r)
    return r;
  free(l);
  return 0;
}

/* The light is ready when it is made. */
static HRESULT STDMETHODCALLTYPE light_Initialize(IDirect3DLight FAR *This, LPDIRECT3D d3d) {
  (void)This;
  (void)d3d;
  return DDERR_ALREADYINITIALIZED;
}

/* Changes the light. A D3DLIGHT (without flags) is always active. */
static HRESULT STDMETHODCALLTYPE light_SetLight(IDirect3DLight FAR *This, LPD3DLIGHT d) {
  d3d_light *l = LIGHT(This);
  if (!d || d->dwSize < sizeof(D3DLIGHT))
    return DDERR_INVALIDPARAMS;
  if (d->dltType < D3DLIGHT_POINT || d->dltType > D3DLIGHT_GLSPOT)
    return DDERR_INVALIDPARAMS;
  if (d->dwSize >= sizeof(D3DLIGHT2)) {
    l->l = *(const D3DLIGHT2 *)(const void *)d;
  } else {
    memcpy(&l->l, d, sizeof(D3DLIGHT));
    l->l.dwFlags = D3DLIGHT_ACTIVE;
  }
  l->l.dwSize = sizeof(D3DLIGHT2);
  return D3D_OK;
}

/* Gives the light, as a D3DLIGHT or a D3DLIGHT2. */
static HRESULT STDMETHODCALLTYPE light_GetLight(IDirect3DLight FAR *This, LPD3DLIGHT d) {
  d3d_light *l = LIGHT(This);
  DWORD size;
  if (!d || d->dwSize < sizeof(D3DLIGHT))
    return DDERR_INVALIDPARAMS;
  size = d->dwSize >= sizeof(D3DLIGHT2) ? (DWORD)sizeof(D3DLIGHT2) : (DWORD)sizeof(D3DLIGHT);
  memcpy((BYTE *)d + sizeof(DWORD), (const BYTE *)&l->l + sizeof(DWORD), size - sizeof(DWORD));
  return D3D_OK;
}

static const IDirect3DLightVtbl light_vtbl = {light_QueryInterface, light_AddRef,
                                              light_Release,        light_Initialize,
                                              light_SetLight,       light_GetLight};

/* Gives the light of an IDirect3DLight pointer of softgfx. */
d3d_light *d3d_light_from(const void FAR *p) {
  const IDirect3DLight FAR *i = (const IDirect3DLight FAR *)p;
  if (!i || i->lpVtbl != (const void *)&light_vtbl)
    return NULL;
  return LIGHT(i);
}

/* Makes a light. */
HRESULT d3d_light_create(LPDIRECT3DLIGHT FAR *out) {
  d3d_light *l;
  if (!out)
    return DDERR_INVALIDPARAMS;
  l = (d3d_light *)calloc(1, sizeof(*l));
  if (!l)
    return E_OUTOFMEMORY;
  l->iface.lpVtbl = (void *)&light_vtbl; /* const in some headers only */
  l->ref = 1;
  l->l.dwSize = sizeof(l->l);
  *out = &l->iface;
  return D3D_OK;
}

/* ---- Viewports ---- */

/* Removes the viewport vp from its device. */
void d3d_viewport_detach(d3d_viewport *vp) {
  d3d_device *dev = vp->dev;
  d3d_viewport **pp;
  if (!dev)
    return;
  for (pp = &dev->vps; *pp; pp = &(*pp)->next)
    if (*pp == vp) {
      *pp = vp->next;
      break;
    }
  if (dev->cur == vp)
    dev->cur = NULL;
  vp->dev = NULL;
  vp->next = NULL;
  vp->iface.lpVtbl->Release(&vp->iface);
}

/* Gives an interface of the object. */
static HRESULT STDMETHODCALLTYPE vp_QueryInterface(IDirect3DViewport2 FAR *This, REFIID riid,
                                                   LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DViewport2)) {
    VP(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DViewport)) {
    VP(This)->ref++;
    *ppv = &VP(This)->iface1;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DViewport3)) {
    VP(This)->ref++;
    *ppv = &VP(This)->iface3;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE vp_AddRef(IDirect3DViewport2 FAR *This) {
  return ++VP(This)->ref;
}

/* Removes a reference. After the last one, removes the lights and frees
 * the viewport. A device keeps a reference to each of its viewports. */
static ULONG STDMETHODCALLTYPE vp_Release(IDirect3DViewport2 FAR *This) {
  d3d_viewport *vp = VP(This);
  ULONG r = --vp->ref;
  if (r)
    return r;
  while (vp->lights) {
    d3d_light *l = vp->lights;
    vp->lights = l->next;
    l->vp = NULL;
    l->next = NULL;
    l->iface.lpVtbl->Release(&l->iface);
  }
  free(vp);
  return 0;
}

/* The viewport is ready when it is made. */
static HRESULT STDMETHODCALLTYPE vp_Initialize(IDirect3DViewport2 FAR *This, LPDIRECT3D d3d) {
  (void)This;
  (void)d3d;
  return DDERR_ALREADYINITIALIZED;
}

/* Gives the viewport as a D3DVIEWPORT: the clip volume is -MaxX to MaxX
 * and -MaxY to MaxY. */
static HRESULT STDMETHODCALLTYPE vp_GetViewport(IDirect3DViewport2 FAR *This, LPD3DVIEWPORT d) {
  d3d_viewport *vp = VP(This);
  if (!d || d->dwSize < sizeof(D3DVIEWPORT))
    return DDERR_INVALIDPARAMS;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  d->dwX = vp->vp.dwX;
  d->dwY = vp->vp.dwY;
  d->dwWidth = vp->vp.dwWidth;
  d->dwHeight = vp->vp.dwHeight;
  d->dvMaxX = vp->vp.dvClipWidth * 0.5f;
  d->dvMaxY = vp->vp.dvClipHeight * 0.5f;
  d->dvScaleX = vp->vp.dvClipWidth != 0.0f ? (float)vp->vp.dwWidth / vp->vp.dvClipWidth : 0.0f;
  d->dvScaleY = vp->vp.dvClipHeight != 0.0f ? (float)vp->vp.dwHeight / vp->vp.dvClipHeight : 0.0f;
  d->dvMinZ = vp->vp.dvMinZ;
  d->dvMaxZ = vp->vp.dvMaxZ;
  return D3D_OK;
}

/* Sets the viewport from a D3DVIEWPORT. softgfx uses dvMaxX and dvMaxY
 * for the clip volume and maps it to the full viewport; it does not
 * use dvScaleX and dvScaleY. */
static HRESULT STDMETHODCALLTYPE vp_SetViewport(IDirect3DViewport2 FAR *This, LPD3DVIEWPORT d) {
  d3d_viewport *vp = VP(This);
  float mx, my;
  if (!d || d->dwSize < sizeof(D3DVIEWPORT))
    return DDERR_INVALIDPARAMS;
  mx = d->dvMaxX > 0.0f ? d->dvMaxX : 1.0f;
  my = d->dvMaxY > 0.0f ? d->dvMaxY : 1.0f;
  vp->vp.dwSize = sizeof(vp->vp);
  vp->vp.dwX = d->dwX;
  vp->vp.dwY = d->dwY;
  vp->vp.dwWidth = d->dwWidth;
  vp->vp.dwHeight = d->dwHeight;
  vp->vp.dvClipX = -mx;
  vp->vp.dvClipY = my;
  vp->vp.dvClipWidth = 2.0f * mx;
  vp->vp.dvClipHeight = 2.0f * my;
  vp->vp.dvMinZ = d->dvMinZ;
  vp->vp.dvMaxZ = d->dvMaxZ;
  if (vp->vp.dvMinZ == 0.0f && vp->vp.dvMaxZ == 0.0f)
    vp->vp.dvMaxZ = 1.0f;
  vp->set = 1;
  return D3D_OK;
}

/* Gives the clip code of the clip-space point (x, y, z, w) for the
 * clip volume of vp. */
static DWORD clip_code(const D3DVIEWPORT2 *vp, float x, float y, float z, float w) {
  DWORD c = 0;
  float x0 = vp->dvClipX * w, x1 = (vp->dvClipX + vp->dvClipWidth) * w;
  float y1 = vp->dvClipY * w, y0 = (vp->dvClipY - vp->dvClipHeight) * w;
  if (x < x0)
    c |= D3DCLIP_LEFT;
  if (x > x1)
    c |= D3DCLIP_RIGHT;
  if (y > y1)
    c |= D3DCLIP_TOP;
  if (y < y0)
    c |= D3DCLIP_BOTTOM;
  if (z < 0.0f)
    c |= D3DCLIP_FRONT;
  if (z > w)
    c |= D3DCLIP_BACK;
  return c;
}

/* Transforms D3DVERTEX values to D3DTLVERTEX values with the matrices
 * of the device. *offscreen is 1 when all the vertices are outside one
 * plane of the clip volume (D3DTRANSFORM_CLIPPED only). */
static HRESULT STDMETHODCALLTYPE vp_TransformVertices(IDirect3DViewport2 FAR *This, DWORD count,
                                                      LPD3DTRANSFORMDATA td, DWORD flags,
                                                      LPDWORD offscreen) {
  d3d_viewport *vp = VP(This);
  d3d_device *dev = vp->dev;
  D3DMATRIX m;
  const float *a, *b, *c;
  DWORD i, cand = 0xFFFFFFFFUL, cor = 0;
  float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
  int k, j;
  if (!td || !offscreen || !td->lpIn || !td->lpOut)
    return DDERR_INVALIDPARAMS;
  if (!dev)
    return D3DERR_VIEWPORTHASNODEVICE;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  /* m = world * view * projection. */
  {
    float t[16];
    a = &dev->world._11;
    b = &dev->view._11;
    for (k = 0; k < 4; k++)
      for (j = 0; j < 4; j++)
        t[k * 4 + j] = a[k * 4] * b[j] + a[k * 4 + 1] * b[4 + j] + a[k * 4 + 2] * b[8 + j] +
                       a[k * 4 + 3] * b[12 + j];
    c = &dev->proj._11;
    for (k = 0; k < 4; k++)
      for (j = 0; j < 4; j++)
        (&m._11)[k * 4 + j] = t[k * 4] * c[j] + t[k * 4 + 1] * c[4 + j] +
                              t[k * 4 + 2] * c[8 + j] + t[k * 4 + 3] * c[12 + j];
  }
  for (i = 0; i < count; i++) {
    const float *in = (const float *)(const void *)((const BYTE *)td->lpIn + (size_t)i * td->dwInSize);
    BYTE *outp = (BYTE *)td->lpOut + (size_t)i * td->dwOutSize;
    const float *mm = &m._11;
    float x = in[0] * mm[0] + in[1] * mm[4] + in[2] * mm[8] + mm[12];
    float y = in[0] * mm[1] + in[1] * mm[5] + in[2] * mm[9] + mm[13];
    float z = in[0] * mm[2] + in[1] * mm[6] + in[2] * mm[10] + mm[14];
    float w = in[0] * mm[3] + in[1] * mm[7] + in[2] * mm[11] + mm[15];
    float out[4], rhw = w != 0.0f ? 1.0f / w : 1.0f;
    DWORD code = clip_code(&vp->vp, x, y, z, w);
    cand &= code;
    cor |= code;
    out[0] = (float)vp->vp.dwX +
             (x * rhw - vp->vp.dvClipX) * (float)vp->vp.dwWidth / vp->vp.dvClipWidth;
    out[1] = (float)vp->vp.dwY +
             (vp->vp.dvClipY - y * rhw) * (float)vp->vp.dwHeight / vp->vp.dvClipHeight;
    out[2] = z * rhw;
    out[3] = rhw;
    memcpy(outp, out, sizeof(out));
    if (out[0] < minx)
      minx = out[0];
    if (out[0] > maxx)
      maxx = out[0];
    if (out[1] < miny)
      miny = out[1];
    if (out[1] > maxy)
      maxy = out[1];
  }
  if (!count)
    cand = 0;
  td->dwClipIntersection = cand;
  td->dwClipUnion = cor;
  if (count) {
    td->drExtent.x1 = (LONG)minx;
    td->drExtent.y1 = (LONG)miny;
    td->drExtent.x2 = (LONG)maxx + 1;
    td->drExtent.y2 = (LONG)maxy + 1;
  }
  *offscreen = (flags & D3DTRANSFORM_CLIPPED) && cand ? 1 : 0;
  return D3D_OK;
}

/* Not supported (DirectX 5 does not support it too). */
static HRESULT STDMETHODCALLTYPE vp_LightElements(IDirect3DViewport2 FAR *This, DWORD count,
                                                  LPD3DLIGHTDATA d) {
  (void)This;
  (void)count;
  (void)d;
  return DDERR_UNSUPPORTED;
}

/* Sets the background material, which Clear uses. */
static HRESULT STDMETHODCALLTYPE vp_SetBackground(IDirect3DViewport2 FAR *This,
                                                  D3DMATERIALHANDLE h) {
  if (h && !d3d_material_get(h))
    return DDERR_INVALIDPARAMS;
  VP(This)->bg = h;
  return D3D_OK;
}

/* Gives the background material. */
static HRESULT STDMETHODCALLTYPE vp_GetBackground(IDirect3DViewport2 FAR *This,
                                                  LPD3DMATERIALHANDLE h, LPBOOL valid) {
  if (!h || !valid)
    return DDERR_INVALIDPARAMS;
  *h = VP(This)->bg;
  *valid = VP(This)->bg != 0;
  return D3D_OK;
}

/* Not supported: a background depth surface. */
static HRESULT STDMETHODCALLTYPE vp_SetBackgroundDepth(IDirect3DViewport2 FAR *This,
                                                       LPDIRECTDRAWSURFACE s) {
  (void)This;
  (void)s;
  return DDERR_UNSUPPORTED;
}

/* Gives no background depth surface. */
static HRESULT STDMETHODCALLTYPE vp_GetBackgroundDepth(IDirect3DViewport2 FAR *This,
                                                       LPDIRECTDRAWSURFACE FAR *s, LPBOOL valid) {
  (void)This;
  if (!s || !valid)
    return DDERR_INVALIDPARAMS;
  *s = NULL;
  *valid = FALSE;
  return D3D_OK;
}

/* Clears rectangles of the render target and of the depth buffer. The
 * color is the diffuse color of the background material. */
static HRESULT STDMETHODCALLTYPE vp_Clear(IDirect3DViewport2 FAR *This, DWORD count, LPD3DRECT r,
                                          DWORD flags) {
  d3d_viewport *vp = VP(This);
  d3d_material *m;
  D3DCOLOR color = 0;
  if (!vp->dev)
    return D3DERR_VIEWPORTHASNODEVICE;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  m = d3d_material_get(vp->bg);
  if (m) {
    float c[4];
    int i;
    DWORD v[4];
    c[0] = m->m.diffuse.a;
    c[1] = m->m.diffuse.r;
    c[2] = m->m.diffuse.g;
    c[3] = m->m.diffuse.b;
    for (i = 0; i < 4; i++)
      v[i] = c[i] <= 0.0f ? 0 : (c[i] >= 1.0f ? 255 : (DWORD)(c[i] * 255.0f + 0.5f));
    color = (v[0] << 24) | (v[1] << 16) | (v[2] << 8) | v[3];
  }
  return d3d_device_clear(vp->dev, &vp->vp, count, r, flags, color);
}

/* Adds a light to the viewport. */
static HRESULT STDMETHODCALLTYPE vp_AddLight(IDirect3DViewport2 FAR *This, LPDIRECT3DLIGHT li) {
  d3d_viewport *vp = VP(This);
  d3d_light *l = d3d_light_from(li), **pp;
  if (!l)
    return DDERR_INVALIDPARAMS;
  if (l->vp)
    return D3DERR_LIGHTHASVIEWPORT;
  l->iface.lpVtbl->AddRef(&l->iface);
  l->vp = vp;
  l->next = NULL;
  for (pp = &vp->lights; *pp; pp = &(*pp)->next)
    ;
  *pp = l;
  return D3D_OK;
}

/* Removes a light from the viewport. */
static HRESULT STDMETHODCALLTYPE vp_DeleteLight(IDirect3DViewport2 FAR *This,
                                                LPDIRECT3DLIGHT li) {
  d3d_viewport *vp = VP(This);
  d3d_light *l = d3d_light_from(li), **pp;
  if (!l)
    return DDERR_INVALIDPARAMS;
  if (l->vp != vp)
    return D3DERR_LIGHTNOTINTHISVIEWPORT;
  for (pp = &vp->lights; *pp; pp = &(*pp)->next)
    if (*pp == l) {
      *pp = l->next;
      break;
    }
  l->vp = NULL;
  l->next = NULL;
  l->iface.lpVtbl->Release(&l->iface);
  return D3D_OK;
}

/* Gives a light of the list of the viewport. */
static HRESULT STDMETHODCALLTYPE vp_NextLight(IDirect3DViewport2 FAR *This, LPDIRECT3DLIGHT ref,
                                              LPDIRECT3DLIGHT FAR *out, DWORD flags) {
  d3d_viewport *vp = VP(This);
  d3d_light *l;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (flags & D3DNEXT_HEAD) {
    l = vp->lights;
  } else if (flags & D3DNEXT_TAIL) {
    for (l = vp->lights; l && l->next; l = l->next)
      ;
  } else {
    d3d_light *r = d3d_light_from(ref);
    if (!r || r->vp != vp)
      return DDERR_INVALIDPARAMS;
    l = r->next;
  }
  if (!l)
    return DDERR_NOTFOUND;
  l->iface.lpVtbl->AddRef(&l->iface);
  *out = &l->iface;
  return D3D_OK;
}

/* Gives the viewport. */
static HRESULT STDMETHODCALLTYPE vp_GetViewport2(IDirect3DViewport2 FAR *This, LPD3DVIEWPORT2 d) {
  d3d_viewport *vp = VP(This);
  if (!d || d->dwSize < sizeof(D3DVIEWPORT2))
    return DDERR_INVALIDPARAMS;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  *d = vp->vp;
  return D3D_OK;
}

/* Sets the viewport. */
static HRESULT STDMETHODCALLTYPE vp_SetViewport2(IDirect3DViewport2 FAR *This, LPD3DVIEWPORT2 d) {
  d3d_viewport *vp = VP(This);
  if (!d || d->dwSize < sizeof(D3DVIEWPORT2) || d->dvClipWidth == 0.0f ||
      d->dvClipHeight == 0.0f)
    return DDERR_INVALIDPARAMS;
  vp->vp = *d;
  if (vp->vp.dvMinZ == 0.0f && vp->vp.dvMaxZ == 0.0f)
    vp->vp.dvMaxZ = 1.0f;
  vp->set = 1;
  return D3D_OK;
}

const IDirect3DViewport2Vtbl d3d_vp2_vtbl = {
    vp_QueryInterface,     vp_AddRef,         vp_Release,           vp_Initialize,
    vp_GetViewport,        vp_SetViewport,    vp_TransformVertices, vp_LightElements,
    vp_SetBackground,      vp_GetBackground,  vp_SetBackgroundDepth, vp_GetBackgroundDepth,
    vp_Clear,              vp_AddLight,       vp_DeleteLight,       vp_NextLight,
    vp_GetViewport2,       vp_SetViewport2};

/* The methods of IDirect3DViewport (DirectX 3). */

/* Gives the IDirect3DViewport2 pointer of an IDirect3DViewport pointer. */
#define V2(p) (&((d3d_viewport *)(void *)((char *)(p)-offsetof(d3d_viewport, iface1)))->iface)

/* Gives an interface of the object (the version 1 interface). */
static HRESULT STDMETHODCALLTYPE vp1_QueryInterface(IDirect3DViewport FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  return vp_QueryInterface(V2(This), riid, ppv);
}

/* Adds a reference to the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE vp1_AddRef(IDirect3DViewport FAR *This) {
  return vp_AddRef(V2(This));
}

/* Removes a reference from the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE vp1_Release(IDirect3DViewport FAR *This) {
  return vp_Release(V2(This));
}

/* IDirect3DViewport::Initialize. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_Initialize(IDirect3DViewport FAR *This, LPDIRECT3D d3d) {
  return vp_Initialize(V2(This), d3d);
}

/* IDirect3DViewport::GetViewport. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_GetViewport(IDirect3DViewport FAR *This, LPD3DVIEWPORT d) {
  return vp_GetViewport(V2(This), d);
}

/* IDirect3DViewport::SetViewport. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_SetViewport(IDirect3DViewport FAR *This, LPD3DVIEWPORT d) {
  return vp_SetViewport(V2(This), d);
}

/* IDirect3DViewport::TransformVertices. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_TransformVertices(IDirect3DViewport FAR *This, DWORD count,
                                                       LPD3DTRANSFORMDATA td, DWORD flags,
                                                       LPDWORD off) {
  return vp_TransformVertices(V2(This), count, td, flags, off);
}

/* IDirect3DViewport::LightElements. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_LightElements(IDirect3DViewport FAR *This, DWORD count,
                                                   LPD3DLIGHTDATA d) {
  return vp_LightElements(V2(This), count, d);
}

/* IDirect3DViewport::SetBackground. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_SetBackground(IDirect3DViewport FAR *This,
                                                   D3DMATERIALHANDLE h) {
  return vp_SetBackground(V2(This), h);
}

/* IDirect3DViewport::GetBackground. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_GetBackground(IDirect3DViewport FAR *This,
                                                   LPD3DMATERIALHANDLE h, LPBOOL valid) {
  return vp_GetBackground(V2(This), h, valid);
}

/* IDirect3DViewport::SetBackgroundDepth. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_SetBackgroundDepth(IDirect3DViewport FAR *This,
                                                        LPDIRECTDRAWSURFACE s) {
  return vp_SetBackgroundDepth(V2(This), s);
}

/* IDirect3DViewport::GetBackgroundDepth. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_GetBackgroundDepth(IDirect3DViewport FAR *This,
                                                        LPDIRECTDRAWSURFACE FAR *s, LPBOOL valid) {
  return vp_GetBackgroundDepth(V2(This), s, valid);
}

/* IDirect3DViewport::Clear. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_Clear(IDirect3DViewport FAR *This, DWORD count, LPD3DRECT r,
                                           DWORD flags) {
  return vp_Clear(V2(This), count, r, flags);
}

/* IDirect3DViewport::AddLight. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_AddLight(IDirect3DViewport FAR *This, LPDIRECT3DLIGHT l) {
  return vp_AddLight(V2(This), l);
}

/* IDirect3DViewport::DeleteLight. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_DeleteLight(IDirect3DViewport FAR *This, LPDIRECT3DLIGHT l) {
  return vp_DeleteLight(V2(This), l);
}

/* IDirect3DViewport::NextLight. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE vp1_NextLight(IDirect3DViewport FAR *This, LPDIRECT3DLIGHT ref,
                                               LPDIRECT3DLIGHT FAR *out, DWORD flags) {
  return vp_NextLight(V2(This), ref, out, flags);
}

static const IDirect3DViewportVtbl vp1_vtbl = {
    vp1_QueryInterface,    vp1_AddRef,        vp1_Release,          vp1_Initialize,
    vp1_GetViewport,       vp1_SetViewport,   vp1_TransformVertices, vp1_LightElements,
    vp1_SetBackground,     vp1_GetBackground, vp1_SetBackgroundDepth, vp1_GetBackgroundDepth,
    vp1_Clear,             vp1_AddLight,      vp1_DeleteLight,      vp1_NextLight};

/* Gives the viewport of an IDirect3DViewport3, IDirect3DViewport2 or
 * IDirect3DViewport pointer of softgfx. */
d3d_viewport *d3d_viewport_from(const void FAR *p) {
  const IDirect3DViewport2 FAR *i = (const IDirect3DViewport2 FAR *)p;
  if (!i)
    return NULL;
  if (i->lpVtbl == (const void *)&d3d_vp2_vtbl)
    return VP(i);
  if (i->lpVtbl == (const void *)&d3d_vp3_vtbl)
    return (d3d_viewport *)(void *)((char *)(void *)i - offsetof(d3d_viewport, iface3));
  if (i->lpVtbl == (const void *)&vp1_vtbl)
    return (d3d_viewport *)(void *)((char *)(void *)i - offsetof(d3d_viewport, iface1));
  return NULL;
}

/* Makes a viewport. */
HRESULT d3d_viewport_create(LPDIRECT3DVIEWPORT2 FAR *out) {
  d3d_viewport *vp;
  if (!out)
    return DDERR_INVALIDPARAMS;
  vp = (d3d_viewport *)calloc(1, sizeof(*vp));
  if (!vp)
    return E_OUTOFMEMORY;
  vp->iface.lpVtbl = (void *)&d3d_vp2_vtbl; /* const in some headers only */
  vp->iface3.lpVtbl = (void *)&d3d_vp3_vtbl;
  vp->iface1.lpVtbl = (void *)&vp1_vtbl; /* const in some headers only */
  vp->ref = 1;
  *out = &vp->iface;
  return D3D_OK;
}
