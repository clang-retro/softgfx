/* d3dcube.c - a Direct3D example for the platforms of softgfx.
 *
 * It sets a 16-bit mode, makes a primary surface with one back buffer
 * and a Z-buffer, and draws a turning cube with a texture and a light.
 * A band of screen vertices with alpha blending is in front of the
 * cube. Each frame flips the surfaces. Push Esc to stop.
 *
 *   d3dcube [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d3dcube: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <d3d.h>
#include <softgfx.h>

#define TEX 64

/* The display modes to try, in order. */
static const int modes[][3] = {{320, 200, 16}, {320, 240, 16}, {640, 480, 16},
                               {320, 200, 32}, {640, 480, 32}};

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3dcube: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Sets m to the identity matrix. */
static void identity(D3DMATRIX *m) {
  memset(m, 0, sizeof(*m));
  m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

/* Sets m to a turn of a about the y axis, then b about the x axis. */
static void rotation(D3DMATRIX *m, float a, float b) {
  float ca = (float)cos(a), sa = (float)sin(a), cb = (float)cos(b), sb = (float)sin(b);
  identity(m);
  m->_11 = ca;
  m->_13 = -sa;
  m->_21 = sa * sb;
  m->_22 = cb;
  m->_23 = ca * sb;
  m->_31 = sa * cb;
  m->_32 = -sb;
  m->_33 = ca * cb;
}

/* Sets m to a perspective projection: field of view fov (radians),
 * aspect width / height, near plane zn and far plane zf. z is 0 at zn
 * and 1 at zf. */
static void perspective(D3DMATRIX *m, float fov, float aspect, float zn, float zf) {
  float h = 1.0f / (float)tan(fov * 0.5f);
  memset(m, 0, sizeof(*m));
  m->_11 = h / aspect;
  m->_22 = h;
  m->_33 = zf / (zf - zn);
  m->_34 = 1.0f;
  m->_43 = -zn * zf / (zf - zn);
}

/* Fills the 24 vertices (4 for each face) and the 36 indices of a cube
 * of size 2 at the origin. The faces are clockwise from the outside. */
static void make_cube(D3DVERTEX *v, WORD *idx) {
  /* For each face: the normal, and the two axes of the face. */
  static const float f[6][9] = {
      {0, 0, -1, 1, 0, 0, 0, 1, 0},  {0, 0, 1, -1, 0, 0, 0, 1, 0}, {-1, 0, 0, 0, 0, -1, 0, 1, 0},
      {1, 0, 0, 0, 0, 1, 0, 1, 0},   {0, 1, 0, 1, 0, 0, 0, 0, 1},  {0, -1, 0, 1, 0, 0, 0, 0, -1}};
  int i, k;
  for (i = 0; i < 6; i++) {
    for (k = 0; k < 4; k++) {
      float su = (k & 1) ? 1.0f : -1.0f, sv = (k & 2) ? -1.0f : 1.0f;
      D3DVERTEX *p = &v[i * 4 + k];
      p->x = f[i][0] + su * f[i][3] + sv * f[i][6];
      p->y = f[i][1] + su * f[i][4] + sv * f[i][7];
      p->z = f[i][2] + su * f[i][5] + sv * f[i][8];
      p->nx = f[i][0];
      p->ny = f[i][1];
      p->nz = f[i][2];
      p->tu = (k & 1) ? 1.0f : 0.0f;
      p->tv = (k & 2) ? 1.0f : 0.0f;
    }
    idx[i * 6 + 0] = (WORD)(i * 4 + 0);
    idx[i * 6 + 1] = (WORD)(i * 4 + 1);
    idx[i * 6 + 2] = (WORD)(i * 4 + 2);
    idx[i * 6 + 3] = (WORD)(i * 4 + 2);
    idx[i * 6 + 4] = (WORD)(i * 4 + 1);
    idx[i * 6 + 5] = (WORD)(i * 4 + 3);
  }
}

/* Draws a checker board with a ring in the locked 16-bit (5-6-5)
 * texture desc. */
static void draw_texture(const DDSURFACEDESC *desc) {
  int x, y;
  for (y = 0; y < TEX; y++) {
    WORD *row = (WORD *)(void *)((BYTE *)desc->lpSurface + (long)y * desc->lPitch);
    for (x = 0; x < TEX; x++) {
      int dx = x - TEX / 2, dy = y - TEX / 2, d = dx * dx + dy * dy;
      int check = ((x / 8) ^ (y / 8)) & 1;
      if (d < 20 * 20 && d > 14 * 14)
        row[x] = 0xFD20; /* orange */
      else
        row[x] = check ? 0xFFFF : 0x041F; /* white and light blue */
    }
  }
}

/* Makes a surface. Gives NULL on failure. */
static LPDIRECTDRAWSURFACE make_surface(LPDIRECTDRAW dd, DWORD caps, int w, int h,
                                        const DDPIXELFORMAT *pf) {
  DDSURFACEDESC desc;
  LPDIRECTDRAWSURFACE s = NULL;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  desc.ddsCaps.dwCaps = caps;
  desc.dwWidth = (DWORD)w;
  desc.dwHeight = (DWORD)h;
  if (pf) {
    desc.dwFlags |= DDSD_PIXELFORMAT;
    desc.ddpfPixelFormat = *pf;
  }
  if (caps & DDSCAPS_ZBUFFER) {
    desc.dwFlags |= DDSD_ZBUFFERBITDEPTH;
    desc.dwZBufferBitDepth = 16;
  }
  if (FAILED(dd->lpVtbl->CreateSurface(dd, &desc, &s, NULL)))
    return NULL;
  return s;
}

/* Sets a screen vertex. */
static void tl(D3DTLVERTEX *v, float x, float y, D3DCOLOR c) {
  memset(v, 0, sizeof(*v));
  v->sx = x;
  v->sy = y;
  v->sz = 0.0f;
  v->rhw = 1.0f;
  v->color = c;
  v->specular = 0xFF000000UL;
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECT3D2 d3d;
  LPDIRECT3DDEVICE2 dev;
  LPDIRECT3DVIEWPORT2 vp;
  LPDIRECT3DMATERIAL2 bg, mat;
  LPDIRECT3DLIGHT light;
  LPDIRECT3DTEXTURE2 tex;
  LPDIRECTDRAWSURFACE primary, back, zbuf, ts;
  D3DMATERIALHANDLE hbg, hmat;
  D3DTEXTUREHANDLE htex;
  D3DVIEWPORT2 v;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATRIX world, view, proj;
  D3DVERTEX cube[24];
  D3DTLVERTEX band[4];
  WORD idx[36];
  D3DRECT r;
  DDSURFACEDESC desc;
  DDPIXELFORMAT pf;
  DDSCAPS caps;
  HRESULT hr;
  HWND hwnd;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, w = 0, h = 0;

  hwnd = SgfxCreateWindow("softgfx Direct3D cube", 320, 200);
  if (!hwnd) {
    printf("d3dcube: no window\n");
    return 1;
  }
  hr = DirectDrawCreate(NULL, &dd, NULL);
  if (FAILED(hr))
    return fail("DirectDrawCreate", hr);
  hr = dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
  if (FAILED(hr))
    return fail("SetCooperativeLevel", hr);
  hr = DDERR_INVALIDMODE;
  for (i = 0; i < (int)(sizeof(modes) / sizeof(modes[0])) && FAILED(hr); i++) {
    hr = dd->lpVtbl->SetDisplayMode(dd, (DWORD)modes[i][0], (DWORD)modes[i][1],
                                    (DWORD)modes[i][2]);
    w = modes[i][0];
    h = modes[i][1];
  }
  if (FAILED(hr))
    return fail("SetDisplayMode", hr);

  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
  desc.dwBackBufferCount = 1;
  hr = dd->lpVtbl->CreateSurface(dd, &desc, &primary, NULL);
  if (FAILED(hr))
    return fail("CreateSurface (primary)", hr);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  hr = primary->lpVtbl->GetAttachedSurface(primary, &caps, &back);
  if (FAILED(hr))
    return fail("GetAttachedSurface", hr);
  zbuf = make_surface(dd, DDSCAPS_ZBUFFER, w, h, NULL);
  if (!zbuf)
    return fail("CreateSurface (Z-buffer)", DDERR_GENERIC);
  hr = back->lpVtbl->AddAttachedSurface(back, zbuf);
  if (FAILED(hr))
    return fail("AddAttachedSurface", hr);

  hr = dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D2, (void **)&d3d);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3D2)", hr);
  hr = d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DHALDevice, back, &dev);
  if (FAILED(hr))
    return fail("CreateDevice", hr);

  /* The viewport and its background. */
  hr = d3d->lpVtbl->CreateViewport(d3d, &vp, NULL);
  if (FAILED(hr))
    return fail("CreateViewport", hr);
  dev->lpVtbl->AddViewport(dev, vp);
  memset(&v, 0, sizeof(v));
  v.dwSize = sizeof(v);
  v.dwWidth = (DWORD)w;
  v.dwHeight = (DWORD)h;
  v.dvClipX = -1.0f;
  v.dvClipY = 1.0f;
  v.dvClipWidth = 2.0f;
  v.dvClipHeight = 2.0f;
  v.dvMaxZ = 1.0f;
  vp->lpVtbl->SetViewport2(vp, &v);
  dev->lpVtbl->SetCurrentViewport(dev, vp);
  d3d->lpVtbl->CreateMaterial(d3d, &bg, NULL);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = 0.05f;
  m.diffuse.g = 0.05f;
  m.diffuse.b = 0.25f;
  m.diffuse.a = 1.0f;
  bg->lpVtbl->SetMaterial(bg, &m);
  bg->lpVtbl->GetHandle(bg, dev, &hbg);
  vp->lpVtbl->SetBackground(vp, hbg);

  /* The material of the cube, a white light and an ambient light. */
  d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  m.ambient.r = m.ambient.g = m.ambient.b = m.ambient.a = 1.0f;
  m.specular.r = m.specular.g = m.specular.b = 0.6f;
  m.power = 20.0f;
  mat->lpVtbl->SetMaterial(mat, &m);
  mat->lpVtbl->GetHandle(mat, dev, &hmat);
  dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_MATERIAL, hmat);
  dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_AMBIENT, RGBA_MAKE(60, 60, 60, 255));
  d3d->lpVtbl->CreateLight(d3d, &light, NULL);
  memset(&l, 0, sizeof(l));
  l.dwSize = sizeof(l);
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvColor.r = l.dcvColor.g = l.dcvColor.b = 1.0f;
  l.dvDirection.x = 0.4f;
  l.dvDirection.y = -0.6f;
  l.dvDirection.z = 0.7f;
  light->lpVtbl->SetLight(light, &l);
  vp->lpVtbl->AddLight(vp, light);

  /* The texture. */
  memset(&pf, 0, sizeof(pf));
  pf.dwSize = sizeof(pf);
  pf.dwFlags = DDPF_RGB;
  pf.dwRGBBitCount = 16;
  pf.dwRBitMask = 0xF800;
  pf.dwGBitMask = 0x07E0;
  pf.dwBBitMask = 0x001F;
  ts = make_surface(dd, DDSCAPS_TEXTURE, TEX, TEX, &pf);
  if (!ts)
    return fail("CreateSurface (texture)", DDERR_GENERIC);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (SUCCEEDED(ts->lpVtbl->Lock(ts, NULL, &desc, DDLOCK_WAIT, NULL))) {
    draw_texture(&desc);
    ts->lpVtbl->Unlock(ts, NULL);
  }
  hr = ts->lpVtbl->QueryInterface(ts, &IID_IDirect3DTexture2, (void **)&tex);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3DTexture2)", hr);
  tex->lpVtbl->GetHandle(tex, dev, &htex);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREHANDLE, htex);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);

  /* The camera is 5 units in front of the cube. */
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)w / (float)h, 1.0f, 20.0f);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_VIEW, &view);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_PROJECTION, &proj);
  make_cube(cube, idx);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = w;
  r.y2 = h;

  for (t = 0; !frames || t < frames; t++) {
    int k;
    float y0 = (float)h * 0.80f, y1 = (float)h * 0.92f;
    if (!SgfxPumpEvents(hwnd))
      break;
    k = SgfxReadKey(hwnd);
    if (k == SGFX_KEY_ESCAPE)
      break;
    rotation(&world, (float)t * 0.03f, 0.5f + (float)t * 0.017f);
    dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &world);
    if (FAILED(dev->lpVtbl->BeginScene(dev)))
      break;
    vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER);
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREHANDLE, htex);
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
    dev->lpVtbl->DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, D3DVT_VERTEX, cube, 24, idx, 36,
                                      D3DDP_WAIT);
    /* A band of screen vertices: red to yellow, half transparent. */
    tl(&band[0], 0.0f, y0, RGBA_MAKE(255, 0, 0, 128));
    tl(&band[1], (float)w, y0, RGBA_MAKE(255, 255, 0, 128));
    tl(&band[2], 0.0f, y1, RGBA_MAKE(255, 0, 0, 128));
    tl(&band[3], (float)w, y1, RGBA_MAKE(255, 255, 0, 128));
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREHANDLE, 0);
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, band, 4, D3DDP_WAIT);
    dev->lpVtbl->EndScene(dev);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  tex->lpVtbl->Release(tex);
  ts->lpVtbl->Release(ts);
  light->lpVtbl->Release(light);
  mat->lpVtbl->Release(mat);
  bg->lpVtbl->Release(bg);
  vp->lpVtbl->Release(vp);
  dev->lpVtbl->Release(dev);
  d3d->lpVtbl->Release(d3d);
  zbuf->lpVtbl->Release(zbuf);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d3dcube: %d frames\n", t);
  return 0;
}
