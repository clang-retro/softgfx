/* viewport.c - the viewports of retained mode.
 *
 * A viewport is a rectangle of a device and a camera frame. The camera
 * looks along its z axis, with its y axis up. The front plane, the back
 * plane and the field (half the size of the view at distance 1) make
 * the projection.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases the contents of a viewport. */
static void vp_free(rm_obj *o) {
  rm_vp *v = (rm_vp *)o;
  if (v->ivp) {
    if (v->dev && v->dev->d3ddev)
      v->dev->d3ddev->lpVtbl->DeleteViewport(v->dev->d3ddev, v->ivp);
    v->ivp->lpVtbl->Release(v->ivp);
  }
  if (v->dev)
    rm_list_remove(&v->dev->viewports, rm_list_find(&v->dev->viewports, v), 0);
  rm_unref(v->dev);
  rm_unref(v->camera);
}

/* Makes a viewport without a device. */
rm_vp *rm_vp_new(rm_d3drm *rm) {
  rm_vp *v = (rm_vp *)rm_obj_new(rm, RM_KIND_VP, sizeof(rm_vp), offsetof(rm_vp, if1),
                                 "Viewport", vp_free);
  if (!v)
    return NULL;
  v->front = 1.0f;
  v->back = 100.0f;
  v->field = 0.5f;
  v->projection = D3DRMPROJECT_PERSPECTIVE;
  v->uniform = TRUE;
  return v;
}

/* Sets the rectangle of the Direct3D viewport. */
static HRESULT set_rect(rm_vp *v) {
  D3DVIEWPORT2 d;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwX = (DWORD)v->x;
  d.dwY = (DWORD)v->y;
  d.dwWidth = v->w;
  d.dwHeight = v->h;
  d.dvClipX = -1.0f;
  d.dvClipY = 1.0f;
  d.dvClipWidth = 2.0f;
  d.dvClipHeight = 2.0f;
  d.dvMinZ = 0.0f;
  d.dvMaxZ = 1.0f;
  return v->ivp->lpVtbl->SetViewport2(v->ivp, &d) == D3D_OK ? D3DRM_OK : D3DRMERR_BADVALUE;
}

/* IDirect3DRMViewport::Init. */
HRESULT rm_vp_Init(rm_vp *v, rm_dev *dev, rm_frame *camera, DWORD x, DWORD y, DWORD w,
                   DWORD h) {
  if (!dev || !camera)
    return D3DRMERR_BADOBJECT;
  if (v->dev)
    return D3DRMERR_BADOBJECT;
  if (!dev->d3ddev || w == 0 || h == 0 || x + w > dev->w || y + h > dev->h)
    return D3DRMERR_BADVALUE;
  if (dev->d3d->lpVtbl->CreateViewport(dev->d3d, &v->ivp, NULL) != D3D_OK)
    return D3DRMERR_BADDEVICE;
  if (dev->d3ddev->lpVtbl->AddViewport(dev->d3ddev, v->ivp) != D3D_OK)
    return D3DRMERR_BADDEVICE;
  v->x = (LONG)x;
  v->y = (LONG)y;
  v->w = w;
  v->h = h;
  if (set_rect(v) != D3DRM_OK)
    return D3DRMERR_BADVALUE;
  if (rm_list_add(&dev->viewports, v, 0))
    return D3DRMERR_BADALLOC;
  rm_ref(dev);
  rm_ref(camera);
  v->dev = dev;
  v->camera = camera;
  return D3DRM_OK;
}

/* Makes a copy of a viewport (Clone): the same device, camera,
 * rectangle and projection. Gives NULL when the viewport has no device
 * or there is no memory. */
rm_vp *rm_vp_clone(rm_vp *v) {
  rm_vp *n;
  if (!v->dev || !v->camera)
    return NULL;
  n = rm_vp_new(v->hdr.rm);
  if (!n)
    return NULL;
  if (rm_vp_Init(n, v->dev, v->camera, (DWORD)v->x, (DWORD)v->y, v->w, v->h) != D3DRM_OK) {
    rm_unref(n);
    return NULL;
  }
  n->front = v->front;
  n->back = v->back;
  n->field = v->field;
  memcpy(n->plane, v->plane, sizeof(n->plane));
  n->plane_set = v->plane_set;
  n->projection = v->projection;
  n->uniform = v->uniform;
  return n;
}

/* Gives the view and projection transforms of a viewport. */
void rm_vp_matrices(rm_vp *v, D3DRMMATRIX4D view, D3DRMMATRIX4D proj) {
  D3DVALUE l, r, b, t, f = v->field, n = v->front, k = v->back;
  int rh = v->projection == D3DRMPROJECT_RIGHTHANDPERSPECTIVE ||
           v->projection == D3DRMPROJECT_RIGHTHANDORTHOGRAPHIC;
  int ortho = v->projection == D3DRMPROJECT_ORTHOGRAPHIC ||
              v->projection == D3DRMPROJECT_RIGHTHANDORTHOGRAPHIC;
  rm_frame_world(v->camera, view);
  rm_inverse(view, view);
  if (rh) {
    int i;
    for (i = 0; i < 4; i++)
      view[i][2] = -view[i][2];
  }
  if (v->plane_set) {
    l = v->plane[0];
    r = v->plane[1];
    b = v->plane[2];
    t = v->plane[3];
  } else if (!v->uniform || v->w == v->h) {
    l = -f, r = f, b = -f, t = f;
  } else if (v->w > v->h) {
    D3DVALUE a = f * (D3DVALUE)v->h / (D3DVALUE)v->w;
    l = -f, r = f, b = -a, t = a;
  } else {
    D3DVALUE a = f * (D3DVALUE)v->w / (D3DVALUE)v->h;
    l = -a, r = a, b = -f, t = f;
  }
  if (r == l || t == b || k == n) {
    rm_identity(proj);
    return;
  }
  memset(proj, 0, sizeof(D3DRMMATRIX4D));
  proj[0][0] = 2.0f / (r - l);
  proj[1][1] = 2.0f / (t - b);
  if (ortho) {
    proj[3][0] = -(r + l) / (r - l);
    proj[3][1] = -(t + b) / (t - b);
    proj[2][2] = 1.0f / (k - n);
    proj[3][2] = -n / (k - n);
    proj[3][3] = 1.0f;
  } else {
    proj[2][0] = -(r + l) / (r - l);
    proj[2][1] = -(t + b) / (t - b);
    proj[2][2] = k / (k - n);
    proj[3][2] = -n * k / (k - n);
    proj[2][3] = 1.0f;
  }
}

/* Inverts a general 4x4 matrix. Gives 0, or -1 when it has no
 * inverse. */
static int invert4(D3DRMMATRIX4D r, D3DRMMATRIX4D m) {
  D3DVALUE a[4][8];
  int i, j, k;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 8; j++)
      a[i][j] = j < 4 ? m[i][j] : (j - 4 == i ? 1.0f : 0.0f);
  for (i = 0; i < 4; i++) {
    int p = i;
    D3DVALUE d;
    for (k = i + 1; k < 4; k++)
      if ((a[k][i] < 0 ? -a[k][i] : a[k][i]) > (a[p][i] < 0 ? -a[p][i] : a[p][i]))
        p = k;
    if (a[p][i] == 0.0f)
      return -1;
    for (j = 0; j < 8; j++) {
      D3DVALUE t = a[i][j];
      a[i][j] = a[p][j];
      a[p][j] = t;
    }
    d = a[i][i];
    for (j = 0; j < 8; j++)
      a[i][j] /= d;
    for (k = 0; k < 4; k++)
      if (k != i) {
        D3DVALUE f = a[k][i];
        for (j = 0; j < 8; j++)
          a[k][j] -= f * a[i][j];
      }
  }
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      r[i][j] = a[i][j + 4];
  return 0;
}

/* Gives the transform from the world to the clip space of a viewport. */
static void clip_matrix(rm_vp *v, D3DRMMATRIX4D m) {
  D3DRMMATRIX4D view, proj;
  rm_vp_matrices(v, view, proj);
  rm_mul(m, view, proj);
}

/* IDirect3DRMViewport::Transform: from the world to the screen, as a
 * homogeneous vector (divide by w). */
HRESULT rm_vp_Transform(rm_vp *v, D3DRMVECTOR4D FAR *dst, D3DVECTOR FAR *src) {
  D3DRMMATRIX4D m;
  D3DVALUE c[4], w;
  int j;
  if (!dst || !src || !v->camera)
    return D3DRMERR_BADVALUE;
  clip_matrix(v, m);
  for (j = 0; j < 4; j++)
    c[j] = src->x * m[0][j] + src->y * m[1][j] + src->z * m[2][j] + m[3][j];
  w = c[3];
  if (w == 0.0f)
    w = 1e-6f;
  dst->x = ((D3DVALUE)v->x + (c[0] / w + 1.0f) * 0.5f * (D3DVALUE)v->w) * w;
  dst->y = ((D3DVALUE)v->y + (1.0f - c[1] / w) * 0.5f * (D3DVALUE)v->h) * w;
  dst->z = c[2];
  dst->w = w;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::InverseTransform: from the screen to the world. */
HRESULT rm_vp_InverseTransform(rm_vp *v, D3DVECTOR FAR *dst, D3DRMVECTOR4D FAR *src) {
  D3DRMMATRIX4D m, inv;
  D3DVALUE c[4], p[4], sx, sy;
  int j;
  if (!dst || !src || !v->camera || src->w == 0.0f)
    return D3DRMERR_BADVALUE;
  clip_matrix(v, m);
  if (invert4(inv, m))
    return D3DRMERR_BADVALUE;
  sx = src->x / src->w;
  sy = src->y / src->w;
  c[0] = ((sx - (D3DVALUE)v->x) * 2.0f / (D3DVALUE)v->w - 1.0f) * src->w;
  c[1] = (1.0f - (sy - (D3DVALUE)v->y) * 2.0f / (D3DVALUE)v->h) * src->w;
  c[2] = src->z;
  c[3] = src->w;
  for (j = 0; j < 4; j++)
    p[j] = c[0] * inv[0][j] + c[1] * inv[1][j] + c[2] * inv[2][j] + c[3] * inv[3][j];
  if (p[3] == 0.0f)
    return D3DRMERR_BADVALUE;
  *dst = rm_vec(p[0] / p[3], p[1] / p[3], p[2] / p[3]);
  return D3DRM_OK;
}

/* Draws the background image of a scene over the viewport. */
static void draw_bg_image(rm_vp *v, rm_tex *t) {
  LPDIRECT3DDEVICE2 d = v->dev->d3ddev;
  D3DTLVERTEX q[4];
  D3DTEXTUREHANDLE h = rm_tex_handle(t, v->dev);
  int i;
  if (!h)
    return;
  memset(q, 0, sizeof(q));
  for (i = 0; i < 4; i++) {
    q[i].sx = (D3DVALUE)v->x + ((i & 1) ? (D3DVALUE)v->w : 0.0f);
    q[i].sy = (D3DVALUE)v->y + ((i & 2) ? (D3DVALUE)v->h : 0.0f);
    q[i].sz = 0.9999f;
    q[i].rhw = 1.0f;
    q[i].color = 0xFFFFFFFFUL;
    q[i].specular = 0xFF000000UL;
    q[i].tu = (i & 1) ? 1.0f : 0.0f;
    q[i].tv = (i & 2) ? 1.0f : 0.0f;
  }
  if (d->lpVtbl->BeginScene(d) != D3D_OK)
    return;
  d->lpVtbl->SetCurrentViewport(d, v->ivp);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREHANDLE, h);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZENABLE, FALSE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGENABLE, FALSE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATE);
  d->lpVtbl->DrawPrimitive(d, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, q, 4, D3DDP_WAIT);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREHANDLE, 0);
  d->lpVtbl->EndScene(d);
}

/* Gives the depth (0 to 1) of the point (x, y) of a locked depth
 * surface with bits bits for each point. */
static D3DVALUE depth_at(const DDSURFACEDESC *d, DWORD bits, DWORD x, DWORD y) {
  const unsigned char *row = (const unsigned char *)d->lpSurface + (size_t)y * (size_t)d->lPitch;
  if (bits == 32)
    return (D3DVALUE)((double)((const uint32_t *)row)[x] / 4294967295.0);
  if (bits == 24) {
    const unsigned char *p = row + x * 3;
    return (D3DVALUE)((double)(p[0] | (p[1] << 8) | ((unsigned long)p[2] << 16)) / 16777215.0);
  }
  if (bits == 8)
    return (D3DVALUE)row[x] / 255.0f;
  return (D3DVALUE)((const uint16_t *)row)[x] / 65535.0f;
}

/* Writes the depths of a background depth surface to the Z-buffer of a
 * viewport. The surface stretches over the viewport. The device draws
 * one point for each pixel. The blend keeps the colors of the target. */
static void draw_bg_depth(rm_vp *v, LPDIRECTDRAWSURFACE s) {
  LPDIRECT3DDEVICE2 d = v->dev->d3ddev;
  DDSURFACEDESC desc;
  D3DTLVERTEX *row;
  DWORD x, y, bits;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (s->lpVtbl->Lock(s, NULL, &desc, DDLOCK_WAIT | DDLOCK_READONLY, NULL) != DD_OK)
    return;
  if (desc.dwFlags & DDSD_ZBUFFERBITDEPTH)
    bits = desc.dwZBufferBitDepth;
  else if (desc.ddpfPixelFormat.dwFlags & DDPF_ZBUFFER)
    bits = desc.ddpfPixelFormat.dwZBufferBitDepth;
  else
    bits = desc.ddpfPixelFormat.dwRGBBitCount;
  row = (D3DTLVERTEX *)calloc(v->w, sizeof(D3DTLVERTEX));
  if (!row || !desc.dwWidth || !desc.dwHeight || d->lpVtbl->BeginScene(d) != D3D_OK) {
    free(row);
    s->lpVtbl->Unlock(s, NULL);
    return;
  }
  d->lpVtbl->SetCurrentViewport(d, v->ivp);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREHANDLE, 0);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGENABLE, FALSE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZWRITEENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_SRCBLEND, D3DBLEND_ZERO);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
  for (y = 0; y < v->h; y++) {
    DWORD sy = (DWORD)((double)y * (double)desc.dwHeight / (double)v->h);
    for (x = 0; x < v->w; x++) {
      DWORD sx = (DWORD)((double)x * (double)desc.dwWidth / (double)v->w);
      row[x].sx = (D3DVALUE)v->x + (D3DVALUE)x + 0.5f;
      row[x].sy = (D3DVALUE)v->y + (D3DVALUE)y + 0.5f;
      row[x].sz = depth_at(&desc, bits, sx, sy);
      row[x].rhw = 1.0f;
      row[x].color = 0xFFFFFFFFUL;
      row[x].specular = 0xFF000000UL;
    }
    d->lpVtbl->DrawPrimitive(d, D3DPT_POINTLIST, D3DVT_TLVERTEX, row, v->w, D3DDP_WAIT);
  }
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_DESTBLEND, D3DBLEND_ZERO);
  d->lpVtbl->EndScene(d);
  free(row);
  s->lpVtbl->Unlock(s, NULL);
}

/* IDirect3DRMViewport2::Clear: the background color (or image) of the
 * scene of the camera, and the Z-buffer. */
HRESULT rm_vp_Clear2(rm_vp *v, DWORD flags) {
  LPDIRECT3DVIEWPORT3 v3 = NULL;
  rm_frame *scene;
  D3DRECT r;
  DWORD f = 0;
  HRESULT hr;
  if (!v->dev || !v->ivp)
    return D3DRMERR_BADOBJECT;
  scene = rm_frame_root(v->camera);
  if (flags & D3DRMCLEAR_TARGET)
    f |= D3DCLEAR_TARGET;
  if (flags & D3DRMCLEAR_ZBUFFER)
    f |= D3DCLEAR_ZBUFFER;
  if (!f)
    return D3DRM_OK;
  r.x1 = v->x;
  r.y1 = v->y;
  r.x2 = v->x + (LONG)v->w;
  r.y2 = v->y + (LONG)v->h;
  if (v->ivp->lpVtbl->QueryInterface(v->ivp, &IID_IDirect3DViewport3, (void **)&v3) != D3D_OK)
    return D3DRMERR_BADDEVICE;
  hr = v3->lpVtbl->Clear2(v3, 1, &r, f, scene ? scene->bg : 0, 1.0f, 0);
  v3->lpVtbl->Release(v3);
  if (hr != D3D_OK)
    return D3DRMERR_BADDEVICE;
  if ((flags & D3DRMCLEAR_TARGET) && scene && scene->bg_image)
    draw_bg_image(v, scene->bg_image);
  if ((flags & D3DRMCLEAR_ZBUFFER) && scene && scene->bg_depth)
    draw_bg_depth(v, scene->bg_depth);
  return D3DRM_OK;
}

/* IDirect3DRMViewport::Clear. */
HRESULT rm_vp_Clear(rm_vp *v) {
  return rm_vp_Clear2(v, D3DRMCLEAR_ALL);
}

/* IDirect3DRMViewport::Render: draws a frame hierarchy. */
HRESULT rm_vp_Render(rm_vp *v, rm_frame *f) {
  if (!f)
    return D3DRMERR_BADOBJECT;
  if (!v->dev || !v->camera)
    return D3DRMERR_BADOBJECT;
  return rm_render(v, f);
}

/* IDirect3DRMViewport::Configure: a new rectangle. */
HRESULT rm_vp_Configure(rm_vp *v, LONG x, LONG y, DWORD w, DWORD h) {
  if (!v->dev)
    return D3DRMERR_BADOBJECT;
  if (x < 0 || y < 0 || w == 0 || h == 0 || (DWORD)x + w > v->dev->w ||
      (DWORD)y + h > v->dev->h)
    return D3DRMERR_BADVALUE;
  v->x = x;
  v->y = y;
  v->w = w;
  v->h = h;
  return set_rect(v);
}

/* IDirect3DRMViewport::ForceUpdate: the library always updates the
 * whole device. */
HRESULT rm_vp_ForceUpdate(rm_vp *v, DWORD x1, DWORD y1, DWORD x2, DWORD y2) {
  (void)v;
  (void)x1;
  (void)y1;
  (void)x2;
  (void)y2;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::SetCamera. */
HRESULT rm_vp_SetCamera(rm_vp *v, rm_frame *f) {
  if (!f)
    return D3DRMERR_BADOBJECT;
  rm_assign(&v->camera, f);
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetCamera. */
HRESULT rm_vp_GetCamera(rm_vp *v, rm_frame **out) {
  rm_ref(v->camera);
  *out = v->camera;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetDevice. */
HRESULT rm_vp_GetDevice(rm_vp *v, rm_dev **out) {
  rm_ref(v->dev);
  *out = v->dev;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetDirect3DViewport. */
HRESULT rm_vp_GetDirect3DViewport(rm_vp *v, LPDIRECT3DVIEWPORT FAR *out) {
  if (!out)
    return D3DRMERR_BADVALUE;
  *out = NULL;
  if (!v->ivp)
    return D3DRMERR_BADOBJECT;
  return v->ivp->lpVtbl->QueryInterface(v->ivp, &IID_IDirect3DViewport, (void **)out);
}

/* IDirect3DRMViewport::SetFront. */
HRESULT rm_vp_SetFront(rm_vp *v, D3DVALUE z) {
  if (z <= 0.0f || z >= v->back)
    return D3DRMERR_BADVALUE;
  v->front = z;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetFront. */
D3DVALUE rm_vp_GetFront(rm_vp *v) {
  return v->front;
}

/* IDirect3DRMViewport::SetBack. */
HRESULT rm_vp_SetBack(rm_vp *v, D3DVALUE z) {
  if (z <= v->front)
    return D3DRMERR_BADVALUE;
  v->back = z;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetBack. */
D3DVALUE rm_vp_GetBack(rm_vp *v) {
  return v->back;
}

/* IDirect3DRMViewport::SetField. */
HRESULT rm_vp_SetField(rm_vp *v, D3DVALUE f) {
  if (f <= 0.0f)
    return D3DRMERR_BADVALUE;
  v->field = f;
  v->plane_set = 0;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetField. */
D3DVALUE rm_vp_GetField(rm_vp *v) {
  return v->field;
}

/* IDirect3DRMViewport::SetPlane: the edges of the view at distance 1. */
HRESULT rm_vp_SetPlane(rm_vp *v, D3DVALUE l, D3DVALUE r, D3DVALUE b, D3DVALUE t) {
  if (r <= l || t <= b)
    return D3DRMERR_BADVALUE;
  v->plane[0] = l;
  v->plane[1] = r;
  v->plane[2] = b;
  v->plane[3] = t;
  v->plane_set = 1;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetPlane. */
HRESULT rm_vp_GetPlane(rm_vp *v, D3DVALUE FAR *l, D3DVALUE FAR *r, D3DVALUE FAR *b,
                       D3DVALUE FAR *t) {
  D3DRMMATRIX4D view, proj;
  if (!l || !r || !b || !t)
    return D3DRMERR_BADVALUE;
  if (v->plane_set) {
    *l = v->plane[0];
    *r = v->plane[1];
    *b = v->plane[2];
    *t = v->plane[3];
    return D3DRM_OK;
  }
  if (!v->camera) {
    *l = *b = -v->field;
    *r = *t = v->field;
    return D3DRM_OK;
  }
  rm_vp_matrices(v, view, proj);
  *r = 1.0f / proj[0][0];
  *l = -*r;
  *t = 1.0f / proj[1][1];
  *b = -*t;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::SetProjection. */
HRESULT rm_vp_SetProjection(rm_vp *v, D3DRMPROJECTIONTYPE t) {
  if ((unsigned)t > D3DRMPROJECT_RIGHTHANDORTHOGRAPHIC)
    return D3DRMERR_BADVALUE;
  v->projection = t;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetProjection. */
D3DRMPROJECTIONTYPE rm_vp_GetProjection(rm_vp *v) {
  return v->projection;
}

/* IDirect3DRMViewport::SetUniformScaling. */
HRESULT rm_vp_SetUniformScaling(rm_vp *v, BOOL on) {
  v->uniform = on;
  return D3DRM_OK;
}

/* IDirect3DRMViewport::GetUniformScaling. */
BOOL rm_vp_GetUniformScaling(rm_vp *v) {
  return v->uniform;
}

/* IDirect3DRMViewport::GetX. */
LONG rm_vp_GetX(rm_vp *v) {
  return v->x;
}

/* IDirect3DRMViewport::GetY. */
LONG rm_vp_GetY(rm_vp *v) {
  return v->y;
}

/* IDirect3DRMViewport::GetWidth. */
DWORD rm_vp_GetWidth(rm_vp *v) {
  return v->w;
}

/* IDirect3DRMViewport::GetHeight. */
DWORD rm_vp_GetHeight(rm_vp *v) {
  return v->h;
}

/* IDirect3DRMViewport::Pick: sends a ray from the camera through a point
 * of the viewport into the scene. The positions of the picks are in
 * world coordinates. */
HRESULT rm_vp_Pick(rm_vp *v, LONG x, LONG y, rm_array **out) {
  D3DRMVECTOR4D s;
  D3DVECTOR n, f;
  if (!out || !v->camera)
    return D3DRMERR_BADVALUE;
  s.x = (D3DVALUE)x;
  s.y = (D3DVALUE)y;
  s.z = 0.0f;
  s.w = 1.0f;
  if (rm_vp_InverseTransform(v, &n, &s))
    return D3DRMERR_BADVALUE;
  s.z = 1.0f;
  if (rm_vp_InverseTransform(v, &f, &s))
    return D3DRMERR_BADVALUE;
  return rm_pick_ray(rm_frame_root(v->camera), n,
                     rm_norm(rm_vec(f.x - n.x, f.y - n.y, f.z - n.z)), 0, RM_ARR_PICKED, out);
}
