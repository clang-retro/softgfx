/* d3dtnl.c - a Direct3D example of DirectX 7 for the platforms of
 * softgfx.
 *
 * It uses DirectDrawCreateEx, IDirectDraw7, IDirect3D7 and
 * IDirect3DDevice7. A vertex buffer holds a sphere. Three colored point
 * lights turn around the sphere. The device keeps the lights, the
 * material and the viewport. A texture transform moves the checker
 * texture on the sphere. A state block keeps the states of the frame.
 * Each frame flips the surfaces. Push Esc to stop.
 *
 *   d3dtnl [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d3dtnl: N frames" (for the tests).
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
#define RINGS 16
#define SEGS 24
#define NVERT ((RINGS + 1) * (SEGS + 1))
#define NIDX (RINGS * SEGS * 6)
#define PI 3.14159265f

/* The vertex format of the sphere: a position, a normal and one set of
 * texture coordinates. */
#define SPHERE_FVF (D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1)

/* A vertex of the sphere. */
typedef struct {
  float x, y, z;
  float nx, ny, nz;
  float u, v;
} sphere_vertex;

/* The display modes to try, in order. */
static const int modes[][3] = {{320, 200, 16}, {320, 240, 16}, {640, 480, 16},
                               {320, 200, 32}, {640, 480, 32}};

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3dtnl: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Sets m to the identity matrix. */
static void identity(D3DMATRIX *m) {
  memset(m, 0, sizeof(*m));
  m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

/* Sets m to a turn of a about the y axis. */
static void rotation_y(D3DMATRIX *m, float a) {
  float c = (float)cos(a), s = (float)sin(a);
  identity(m);
  m->_11 = c;
  m->_13 = -s;
  m->_31 = s;
  m->_33 = c;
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

/* Fills the vertices and the indices of a sphere of radius 1.5 at the
 * origin. The triangles are clockwise from the outside. */
static void make_sphere(sphere_vertex *v, WORD *idx) {
  int r, s, n = 0;
  for (r = 0; r <= RINGS; r++) {
    float lat = PI * (float)r / RINGS; /* 0 at the top */
    for (s = 0; s <= SEGS; s++) {
      float lon = 2.0f * PI * (float)s / SEGS;
      sphere_vertex *p = &v[r * (SEGS + 1) + s];
      p->nx = (float)(sin(lat) * cos(lon));
      p->ny = (float)cos(lat);
      p->nz = (float)(sin(lat) * sin(lon));
      p->x = 1.5f * p->nx;
      p->y = 1.5f * p->ny;
      p->z = 1.5f * p->nz;
      p->u = 4.0f * (float)s / SEGS;
      p->v = 2.0f * (float)r / RINGS;
    }
  }
  for (r = 0; r < RINGS; r++) {
    for (s = 0; s < SEGS; s++) {
      WORD a = (WORD)(r * (SEGS + 1) + s), b = (WORD)(a + SEGS + 1);
      idx[n++] = a;
      idx[n++] = (WORD)(a + 1);
      idx[n++] = b;
      idx[n++] = b;
      idx[n++] = (WORD)(a + 1);
      idx[n++] = (WORD)(b + 1);
    }
  }
}

/* Makes a surface with IDirectDraw7. Gives NULL on failure. */
static LPDIRECTDRAWSURFACE7 make_surface(LPDIRECTDRAW7 dd, DWORD caps, int w, int h,
                                         const DDPIXELFORMAT *pf) {
  DDSURFACEDESC2 desc;
  LPDIRECTDRAWSURFACE7 s = NULL;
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

/* Makes a 16-bit checker texture of white and gray. Gives NULL on
 * failure. */
static LPDIRECTDRAWSURFACE7 make_texture(LPDIRECTDRAW7 dd) {
  DDPIXELFORMAT pf;
  DDSURFACEDESC2 desc;
  LPDIRECTDRAWSURFACE7 s;
  int x, y;
  memset(&pf, 0, sizeof(pf));
  pf.dwSize = sizeof(pf);
  pf.dwFlags = DDPF_RGB;
  pf.dwRGBBitCount = 16;
  pf.dwRBitMask = 0xF800;
  pf.dwGBitMask = 0x07E0;
  pf.dwBBitMask = 0x001F;
  s = make_surface(dd, DDSCAPS_TEXTURE, TEX, TEX, &pf);
  if (!s)
    return NULL;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (SUCCEEDED(s->lpVtbl->Lock(s, NULL, &desc, DDLOCK_WAIT, NULL))) {
    for (y = 0; y < TEX; y++) {
      WORD *row = (WORD *)(void *)((BYTE *)desc.lpSurface + (long)y * desc.lPitch);
      for (x = 0; x < TEX; x++)
        row[x] = ((x / 16) ^ (y / 16)) & 1 ? 0xFFFF : 0x8410;
    }
    s->lpVtbl->Unlock(s, NULL);
  }
  return s;
}

/* Sets the point light i at the angle a around the sphere, with the
 * color (r, g, b). */
static void set_light(LPDIRECT3DDEVICE7 dev, DWORD i, float a, float r, float g, float b) {
  D3DLIGHT7 l;
  memset(&l, 0, sizeof(l));
  l.dltType = D3DLIGHT_POINT;
  l.dcvDiffuse.r = r;
  l.dcvDiffuse.g = g;
  l.dcvDiffuse.b = b;
  l.dcvSpecular = l.dcvDiffuse;
  l.dvPosition.x = 3.0f * (float)cos(a);
  l.dvPosition.y = 1.5f * (float)sin(a * 1.7f);
  l.dvPosition.z = 3.0f * (float)sin(a);
  l.dvRange = 20.0f;
  l.dvAttenuation0 = 0.2f;
  l.dvAttenuation1 = 0.25f;
  dev->lpVtbl->SetLight(dev, i, &l);
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW7 dd;
  LPDIRECT3D7 d3d;
  LPDIRECT3DDEVICE7 dev;
  LPDIRECT3DVERTEXBUFFER7 vb;
  LPDIRECTDRAWSURFACE7 primary, back, zbuf, tex;
  D3DVERTEXBUFFERDESC vbd;
  D3DVIEWPORT7 v;
  D3DMATERIAL7 m;
  D3DMATRIX world, view, proj, tm;
  WORD idx[NIDX];
  DDSURFACEDESC2 desc;
  DDPIXELFORMAT zpf;
  DDSCAPS2 caps;
  DWORD block = 0;
  HRESULT hr;
  HWND hwnd;
  void *data;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, w = 0, h = 0;

  hwnd = SgfxCreateWindow("softgfx Direct3D 7 lights", 320, 200);
  if (!hwnd) {
    printf("d3dtnl: no window\n");
    return 1;
  }
  hr = DirectDrawCreateEx(NULL, (void **)&dd, &IID_IDirectDraw7, NULL);
  if (FAILED(hr))
    return fail("DirectDrawCreateEx", hr);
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

  hr = dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D7, (void **)&d3d);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3D7)", hr);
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
  hr = d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DTnLHalDevice, back, &dev);
  if (FAILED(hr))
    return fail("CreateDevice", hr);

  /* The viewport, the material and the lights are in the device. */
  memset(&v, 0, sizeof(v));
  v.dwWidth = (DWORD)w;
  v.dwHeight = (DWORD)h;
  v.dvMaxZ = 1.0f;
  dev->lpVtbl->SetViewport(dev, &v);
  memset(&m, 0, sizeof(m));
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  m.ambient = m.diffuse;
  m.specular.r = m.specular.g = m.specular.b = 0.6f;
  m.power = 20.0f;
  dev->lpVtbl->SetMaterial(dev, &m);
  for (i = 0; i < 3; i++)
    dev->lpVtbl->LightEnable(dev, (DWORD)i, TRUE);

  /* Record the states of the frame in a state block. */
  tex = make_texture(dd);
  if (!tex)
    return fail("the texture", DDERR_GENERIC);
  dev->lpVtbl->BeginStateBlock(dev);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, TRUE);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_SPECULARENABLE, TRUE);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_AMBIENT, RGBA_MAKE(30, 30, 30, 255));
  dev->lpVtbl->SetTexture(dev, 0, tex);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
  hr = dev->lpVtbl->EndStateBlock(dev, &block);
  if (FAILED(hr))
    return fail("EndStateBlock", hr);

  /* The vertex buffer of the sphere. */
  memset(&vbd, 0, sizeof(vbd));
  vbd.dwSize = sizeof(vbd);
  vbd.dwCaps = D3DVBCAPS_SYSTEMMEMORY | D3DVBCAPS_WRITEONLY;
  vbd.dwFVF = SPHERE_FVF;
  vbd.dwNumVertices = NVERT;
  hr = d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &vb, 0);
  if (FAILED(hr))
    return fail("CreateVertexBuffer", hr);
  hr = vb->lpVtbl->Lock(vb, DDLOCK_WAIT | DDLOCK_WRITEONLY, &data, NULL);
  if (FAILED(hr))
    return fail("Lock (vertex buffer)", hr);
  make_sphere((sphere_vertex *)data, idx);
  vb->lpVtbl->Unlock(vb);
  vb->lpVtbl->Optimize(vb, dev, 0);

  /* The camera is 5 units in front of the sphere. */
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)w / (float)h, 1.0f, 20.0f);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_VIEW, &view);
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_PROJECTION, &proj);

  for (t = 0; !frames || t < frames; t++) {
    float a = (float)t * 0.03f;
    int k;
    if (!SgfxPumpEvents(hwnd))
      break;
    k = SgfxReadKey(hwnd);
    if (k == SGFX_KEY_ESCAPE)
      break;
    dev->lpVtbl->ApplyStateBlock(dev, block);
    rotation_y(&world, a * 0.5f);
    dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &world);
    /* For 2D coordinates, the third row of the matrix moves them. */
    identity(&tm);
    tm._31 = a * 0.2f;
    dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_TEXTURE0, &tm);
    set_light(dev, 0, a, 1.0f, 0.2f, 0.2f);
    set_light(dev, 1, a + 2.1f, 0.2f, 1.0f, 0.2f);
    set_light(dev, 2, a + 4.2f, 0.3f, 0.3f, 1.0f);
    if (FAILED(dev->lpVtbl->BeginScene(dev)))
      break;
    dev->lpVtbl->Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                       RGBA_MAKE(20, 20, 40, 255), 1.0f, 0);
    dev->lpVtbl->DrawIndexedPrimitiveVB(dev, D3DPT_TRIANGLELIST, vb, 0, NVERT, idx, NIDX, 0);
    dev->lpVtbl->EndScene(dev);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  dev->lpVtbl->DeleteStateBlock(dev, block);
  dev->lpVtbl->SetTexture(dev, 0, NULL);
  vb->lpVtbl->Release(vb);
  tex->lpVtbl->Release(tex);
  dev->lpVtbl->Release(dev);
  d3d->lpVtbl->Release(d3d);
  zbuf->lpVtbl->Release(zbuf);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d3dtnl: %d frames\n", t);
  return 0;
}
