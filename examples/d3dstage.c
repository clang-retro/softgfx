/* d3dstage.c - a Direct3D example of DirectX 6 for the platforms of
 * softgfx.
 *
 * It uses IDirectDraw4, IDirect3D3 and IDirect3DDevice3. A vertex
 * buffer holds a cube with a normal and two sets of texture
 * coordinates on each vertex (a flexible vertex format). Two texture
 * stages multiply a checker texture by a light map texture. A light
 * shines on the cube. Each frame flips the surfaces. Push Esc to stop.
 *
 *   d3dstage [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d3dstage: N frames" (for the tests).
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

/* The vertex format of the cube: a position, a normal and two sets of
 * texture coordinates. */
#define CUBE_FVF (D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX2)

/* A vertex of the cube. */
typedef struct {
  float x, y, z;
  float nx, ny, nz;
  float u0, v0; /* the checker texture */
  float u1, v1; /* the light map */
} cube_vertex;

/* The display modes to try, in order. */
static const int modes[][3] = {{320, 200, 16}, {320, 240, 16}, {640, 480, 16},
                               {320, 200, 32}, {640, 480, 32}};

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3dstage: %s failed (0x%08lx)\n", what, (unsigned long)hr);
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
 * aspect width / height, near plane zn and far plane zf. */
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
 * of size 2 at the origin. The faces are clockwise from the outside.
 * The checker texture repeats two times on each face. */
static void make_cube(cube_vertex *v, WORD *idx) {
  /* For each face: the normal, and the two axes of the face. */
  static const float f[6][9] = {
      {0, 0, -1, 1, 0, 0, 0, 1, 0},  {0, 0, 1, -1, 0, 0, 0, 1, 0}, {-1, 0, 0, 0, 0, -1, 0, 1, 0},
      {1, 0, 0, 0, 0, 1, 0, 1, 0},   {0, 1, 0, 1, 0, 0, 0, 0, 1},  {0, -1, 0, 1, 0, 0, 0, 0, -1}};
  int i, k;
  for (i = 0; i < 6; i++) {
    for (k = 0; k < 4; k++) {
      float su = (k & 1) ? 1.0f : -1.0f, sv = (k & 2) ? -1.0f : 1.0f;
      cube_vertex *p = &v[i * 4 + k];
      p->x = f[i][0] + su * f[i][3] + sv * f[i][6];
      p->y = f[i][1] + su * f[i][4] + sv * f[i][7];
      p->z = f[i][2] + su * f[i][5] + sv * f[i][8];
      p->nx = f[i][0];
      p->ny = f[i][1];
      p->nz = f[i][2];
      p->u0 = (k & 1) ? 2.0f : 0.0f;
      p->v0 = (k & 2) ? 2.0f : 0.0f;
      p->u1 = (k & 1) ? 1.0f : 0.0f;
      p->v1 = (k & 2) ? 1.0f : 0.0f;
    }
    idx[i * 6 + 0] = (WORD)(i * 4 + 0);
    idx[i * 6 + 1] = (WORD)(i * 4 + 1);
    idx[i * 6 + 2] = (WORD)(i * 4 + 2);
    idx[i * 6 + 3] = (WORD)(i * 4 + 2);
    idx[i * 6 + 4] = (WORD)(i * 4 + 1);
    idx[i * 6 + 5] = (WORD)(i * 4 + 3);
  }
}

/* Draws a texture in the locked 16-bit (5-6-5) surface desc. With
 * light 0, a checker board of green and white. With light 1, a light
 * map: bright in the center and dark at the edges. */
static void draw_texture(const DDSURFACEDESC2 *desc, int light) {
  int x, y;
  for (y = 0; y < TEX; y++) {
    WORD *row = (WORD *)(void *)((BYTE *)desc->lpSurface + (long)y * desc->lPitch);
    for (x = 0; x < TEX; x++) {
      if (light) {
        int dx = x - TEX / 2, dy = y - TEX / 2, d = dx * dx + dy * dy;
        int b = 255 - d * 255 / (TEX * TEX / 2);
        if (b < 40)
          b = 40;
        row[x] = (WORD)(((b >> 3) << 11) | ((b >> 2) << 5) | (b >> 3));
      } else {
        row[x] = ((x / 8) ^ (y / 8)) & 1 ? 0xFFFF : 0x2E89; /* white and green */
      }
    }
  }
}

/* Makes a surface with IDirectDraw4. Gives NULL on failure. */
static LPDIRECTDRAWSURFACE4 make_surface(LPDIRECTDRAW4 dd, DWORD caps, int w, int h,
                                         const DDPIXELFORMAT *pf) {
  DDSURFACEDESC2 desc;
  LPDIRECTDRAWSURFACE4 s = NULL;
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
  if (FAILED(dd->lpVtbl->CreateSurface(dd, &desc, &s, NULL)))
    return NULL;
  return s;
}

/* Makes a 16-bit texture and gives its IDirect3DTexture2 interface.
 * Gives NULL on failure. */
static LPDIRECT3DTEXTURE2 make_texture(LPDIRECTDRAW4 dd, int light, LPDIRECTDRAWSURFACE4 *surf) {
  DDPIXELFORMAT pf;
  DDSURFACEDESC2 desc;
  LPDIRECT3DTEXTURE2 tex = NULL;
  LPDIRECTDRAWSURFACE4 s;
  memset(&pf, 0, sizeof(pf));
  pf.dwSize = sizeof(pf);
  pf.dwFlags = DDPF_RGB;
  pf.dwRGBBitCount = 16;
  pf.dwRBitMask = 0xF800;
  pf.dwGBitMask = 0x07E0;
  pf.dwBBitMask = 0x001F;
  s = make_surface(dd, DDSCAPS_TEXTURE, TEX, TEX, &pf);
  *surf = s;
  if (!s)
    return NULL;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (SUCCEEDED(s->lpVtbl->Lock(s, NULL, &desc, DDLOCK_WAIT, NULL))) {
    draw_texture(&desc, light);
    s->lpVtbl->Unlock(s, NULL);
  }
  s->lpVtbl->QueryInterface(s, &IID_IDirect3DTexture2, (void **)&tex);
  return tex;
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd1;
  LPDIRECTDRAW4 dd;
  LPDIRECT3D3 d3d;
  LPDIRECT3DDEVICE3 dev;
  LPDIRECT3DVIEWPORT3 vp;
  LPDIRECT3DMATERIAL3 mat;
  LPDIRECT3DLIGHT light;
  LPDIRECT3DTEXTURE2 checker, lightmap;
  LPDIRECT3DVERTEXBUFFER vb;
  LPDIRECTDRAWSURFACE4 primary, back, zbuf, ts0, ts1;
  D3DVERTEXBUFFERDESC vbd;
  D3DMATERIALHANDLE hmat;
  D3DVIEWPORT2 v;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATRIX world, view, proj;
  WORD idx[36];
  D3DRECT r;
  DDSURFACEDESC2 desc;
  DDPIXELFORMAT zpf;
  DDSCAPS2 caps;
  HRESULT hr;
  HWND hwnd;
  void *data;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, w = 0, h = 0;

  hwnd = SgfxCreateWindow("softgfx Direct3D texture stages", 320, 200);
  if (!hwnd) {
    printf("d3dstage: no window\n");
    return 1;
  }
  hr = DirectDrawCreate(NULL, &dd1, NULL);
  if (FAILED(hr))
    return fail("DirectDrawCreate", hr);
  hr = dd1->lpVtbl->QueryInterface(dd1, &IID_IDirectDraw4, (void **)&dd);
  dd1->lpVtbl->Release(dd1);
  if (FAILED(hr))
    return fail("QueryInterface (IDirectDraw4)", hr);
  hr = dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
  if (FAILED(hr))
    return fail("SetCooperativeLevel", hr);
  hr = DDERR_INVALIDMODE;
  for (i = 0; i < (int)(sizeof(modes) / sizeof(modes[0])) && FAILED(hr); i++) {
    hr = dd->lpVtbl->SetDisplayMode(dd, (DWORD)modes[i][0], (DWORD)modes[i][1],
                                    (DWORD)modes[i][2], 0, 0);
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
  memset(&caps, 0, sizeof(caps));
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  hr = primary->lpVtbl->GetAttachedSurface(primary, &caps, &back);
  if (FAILED(hr))
    return fail("GetAttachedSurface", hr);

  hr = dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D3, (void **)&d3d);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3D3)", hr);

  /* A 16-bit Z-buffer: the format of DirectX 6 is a pixel format. */
  memset(&zpf, 0, sizeof(zpf));
  zpf.dwSize = sizeof(zpf);
  zpf.dwFlags = DDPF_ZBUFFER;
  zpf.dwZBufferBitDepth = 16;
  zpf.dwZBitMask = 0xFFFF;
  zbuf = make_surface(dd, DDSCAPS_ZBUFFER, w, h, &zpf);
  if (!zbuf)
    return fail("CreateSurface (Z-buffer)", DDERR_GENERIC);
  hr = back->lpVtbl->AddAttachedSurface(back, zbuf);
  if (FAILED(hr))
    return fail("AddAttachedSurface", hr);
  hr = d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DHALDevice, back, &dev, NULL);
  if (FAILED(hr))
    return fail("CreateDevice", hr);

  /* The viewport. */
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

  /* The material of the cube, a white light and an ambient light. */
  d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  m.ambient.r = m.ambient.g = m.ambient.b = m.ambient.a = 1.0f;
  mat->lpVtbl->SetMaterial(mat, &m);
  mat->lpVtbl->GetHandle(mat, dev, &hmat);
  dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_MATERIAL, hmat);
  dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_AMBIENT, RGBA_MAKE(70, 70, 70, 255));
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

  /* Stage 0: the checker texture times the lit color. Stage 1: that
   * times the light map, two times bright. */
  checker = make_texture(dd, 0, &ts0);
  lightmap = make_texture(dd, 1, &ts1);
  if (!checker || !lightmap)
    return fail("the textures", DDERR_GENERIC);
  dev->lpVtbl->SetTexture(dev, 0, checker);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
  dev->lpVtbl->SetTexture(dev, 1, lightmap);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLORARG2, D3DTA_CURRENT);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_TEXCOORDINDEX, 1);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
  dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_MINFILTER, D3DTFN_LINEAR);
  hr = dev->lpVtbl->ValidateDevice(dev, NULL);
  if (FAILED(hr))
    return fail("ValidateDevice", hr);

  /* The vertex buffer of the cube. */
  memset(&vbd, 0, sizeof(vbd));
  vbd.dwSize = sizeof(vbd);
  vbd.dwCaps = D3DVBCAPS_SYSTEMMEMORY | D3DVBCAPS_WRITEONLY;
  vbd.dwFVF = CUBE_FVF;
  vbd.dwNumVertices = 24;
  hr = d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &vb, 0, NULL);
  if (FAILED(hr))
    return fail("CreateVertexBuffer", hr);
  hr = vb->lpVtbl->Lock(vb, DDLOCK_WAIT | DDLOCK_WRITEONLY, &data, NULL);
  if (FAILED(hr))
    return fail("Lock (vertex buffer)", hr);
  make_cube((cube_vertex *)data, idx);
  vb->lpVtbl->Unlock(vb);
  vb->lpVtbl->Optimize(vb, dev, 0);

  /* The camera is 5 units in front of the cube. */
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)w / (float)h, 1.0f, 20.0f);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_VIEW, &view);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_PROJECTION, &proj);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = w;
  r.y2 = h;

  for (t = 0; !frames || t < frames; t++) {
    int k;
    if (!SgfxPumpEvents(hwnd))
      break;
    k = SgfxReadKey(hwnd);
    if (k == SGFX_KEY_ESCAPE)
      break;
    rotation(&world, (float)t * 0.025f, 0.4f + (float)t * 0.013f);
    dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &world);
    if (FAILED(dev->lpVtbl->BeginScene(dev)))
      break;
    vp->lpVtbl->Clear2(vp, 1, &r, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, RGBA_MAKE(40, 20, 60, 255),
                       1.0f, 0);
    dev->lpVtbl->DrawIndexedPrimitiveVB(dev, D3DPT_TRIANGLELIST, vb, idx, 36, D3DDP_WAIT);
    dev->lpVtbl->EndScene(dev);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  dev->lpVtbl->SetTexture(dev, 0, NULL);
  dev->lpVtbl->SetTexture(dev, 1, NULL);
  vb->lpVtbl->Release(vb);
  checker->lpVtbl->Release(checker);
  lightmap->lpVtbl->Release(lightmap);
  ts0->lpVtbl->Release(ts0);
  ts1->lpVtbl->Release(ts1);
  light->lpVtbl->Release(light);
  mat->lpVtbl->Release(mat);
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
    printf("d3dstage: %d frames\n", t);
  return 0;
}
