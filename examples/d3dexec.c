/* d3dexec.c - a Direct3D example with the execute buffers of DirectX 3.
 *
 * It sets a 16-bit mode and makes a primary surface with one back
 * buffer. It gets the device from the back buffer (QueryInterface) and
 * draws a turning cube with a texture and a light. One execute buffer
 * holds the vertices and the instructions: the states, a
 * D3DOP_PROCESSVERTICES that transforms and lights the vertices, and
 * the triangles. Each frame changes the world matrix (SetMatrix), runs
 * the buffer and flips the surfaces. Push Esc to stop.
 *
 *   d3dexec [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d3dexec: N frames" (for the tests).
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

#define TEX 32
#define NVERT 24
#define NTRI 12

/* The display modes to try, in order. */
static const int modes[][3] = {{320, 200, 16}, {320, 240, 16}, {640, 480, 16},
                               {320, 200, 32}, {640, 480, 32}};

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3dexec: %s failed (0x%08lx)\n", what, (unsigned long)hr);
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

/* Fills the 24 vertices (4 for each face) and the 12 triangles of a
 * cube of size 2 at the origin. The faces are clockwise from the
 * outside. */
static void make_cube(D3DVERTEX *v, D3DTRIANGLE *tri) {
  /* For each face: the normal, and the two axes of the face. */
  static const float f[6][9] = {
      {0, 0, -1, 1, 0, 0, 0, 1, 0},  {0, 0, 1, -1, 0, 0, 0, 1, 0}, {-1, 0, 0, 0, 0, -1, 0, 1, 0},
      {1, 0, 0, 0, 0, 1, 0, 1, 0},   {0, 1, 0, 1, 0, 0, 0, 0, 1},  {0, -1, 0, 1, 0, 0, 0, 0, -1}};
  int i, k;
  memset(tri, 0, NTRI * sizeof(*tri));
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
    tri[i * 2].v1 = (WORD)(i * 4 + 0);
    tri[i * 2].v2 = (WORD)(i * 4 + 1);
    tri[i * 2].v3 = (WORD)(i * 4 + 2);
    tri[i * 2].wFlags = D3DTRIFLAG_START;
    tri[i * 2 + 1].v1 = (WORD)(i * 4 + 2);
    tri[i * 2 + 1].v2 = (WORD)(i * 4 + 1);
    tri[i * 2 + 1].v3 = (WORD)(i * 4 + 3);
    tri[i * 2 + 1].wFlags = D3DTRIFLAG_EVEN;
  }
}

/* Draws a pattern of diagonal stripes in the locked 16-bit (5-6-5)
 * texture desc. */
static void draw_texture(const DDSURFACEDESC *desc) {
  int x, y;
  for (y = 0; y < TEX; y++) {
    WORD *row = (WORD *)(void *)((BYTE *)desc->lpSurface + (long)y * desc->lPitch);
    for (x = 0; x < TEX; x++)
      row[x] = (((x + y) / 4) & 1) ? 0xFFE0 : 0x07FF; /* yellow and cyan */
  }
}

/* Writes an instruction header to *p and moves *p after it. */
static void op(BYTE **p, BYTE opcode, BYTE size, WORD count) {
  D3DINSTRUCTION i;
  i.bOpcode = opcode;
  i.bSize = size;
  i.wCount = count;
  memcpy(*p, &i, sizeof(i));
  *p += sizeof(i);
}

/* Writes one state instruction to *p and moves *p after it. */
static void state(BYTE **p, BYTE opcode, DWORD type, DWORD value) {
  DWORD s[2]; /* the layout of D3DSTATE */
  op(p, opcode, sizeof(D3DSTATE), 1);
  s[0] = type;
  s[1] = value;
  memcpy(*p, s, sizeof(s));
  *p += sizeof(s);
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECT3D d3d;
  LPDIRECT3DDEVICE dev;
  LPDIRECT3DVIEWPORT vp;
  LPDIRECT3DMATERIAL bg, mat;
  LPDIRECT3DLIGHT light;
  LPDIRECT3DTEXTURE tex;
  LPDIRECT3DEXECUTEBUFFER eb;
  LPDIRECTDRAWSURFACE primary, back, ts;
  D3DMATERIALHANDLE hbg, hmat;
  D3DTEXTUREHANDLE htex;
  D3DMATRIXHANDLE hworld, hview, hproj;
  D3DEXECUTEBUFFERDESC ebd;
  D3DEXECUTEDATA ed;
  D3DPROCESSVERTICES pv;
  D3DVIEWPORT v;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATRIX world, view, proj;
  D3DVERTEX cube[NVERT];
  D3DTRIANGLE tri[NTRI];
  D3DRECT r;
  DDSURFACEDESC desc;
  DDPIXELFORMAT pf;
  DDSCAPS caps;
  HRESULT hr;
  HWND hwnd;
  BYTE *p, *ins;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, w = 0, h = 0;

  hwnd = SgfxCreateWindow("softgfx Direct3D execute buffers", 320, 200);
  if (!hwnd) {
    printf("d3dexec: no window\n");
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

  /* DirectX 3: the Direct3D object comes from DirectDraw, and the
   * device comes from the back buffer. */
  hr = dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D, (void **)&d3d);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3D)", hr);
  hr = back->lpVtbl->QueryInterface(back, &IID_IDirect3DHALDevice, (void **)&dev);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3DDevice)", hr);

  /* The viewport and its background. */
  hr = d3d->lpVtbl->CreateViewport(d3d, &vp, NULL);
  if (FAILED(hr))
    return fail("CreateViewport", hr);
  dev->lpVtbl->AddViewport(dev, vp);
  memset(&v, 0, sizeof(v));
  v.dwSize = sizeof(v);
  v.dwWidth = (DWORD)w;
  v.dwHeight = (DWORD)h;
  v.dvScaleX = (float)w / 2.0f;
  v.dvScaleY = (float)h / 2.0f;
  v.dvMaxX = 1.0f;
  v.dvMaxY = 1.0f;
  v.dvMaxZ = 1.0f;
  vp->lpVtbl->SetViewport(vp, &v);
  d3d->lpVtbl->CreateMaterial(d3d, &bg, NULL);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = 0.20f;
  m.diffuse.g = 0.05f;
  m.diffuse.b = 0.10f;
  m.diffuse.a = 1.0f;
  bg->lpVtbl->SetMaterial(bg, &m);
  bg->lpVtbl->GetHandle(bg, dev, &hbg);
  vp->lpVtbl->SetBackground(vp, hbg);

  /* The material of the cube and a white light. */
  d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  m.ambient.r = m.ambient.g = m.ambient.b = m.ambient.a = 1.0f;
  mat->lpVtbl->SetMaterial(mat, &m);
  mat->lpVtbl->GetHandle(mat, dev, &hmat);
  d3d->lpVtbl->CreateLight(d3d, &light, NULL);
  memset(&l, 0, sizeof(l));
  l.dwSize = sizeof(l);
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvColor.r = l.dcvColor.g = l.dcvColor.b = 1.0f;
  l.dvDirection.x = -0.4f;
  l.dvDirection.y = -0.5f;
  l.dvDirection.z = 0.8f;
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
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
  desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
  desc.dwWidth = TEX;
  desc.dwHeight = TEX;
  desc.ddpfPixelFormat = pf;
  hr = dd->lpVtbl->CreateSurface(dd, &desc, &ts, NULL);
  if (FAILED(hr))
    return fail("CreateSurface (texture)", hr);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (SUCCEEDED(ts->lpVtbl->Lock(ts, NULL, &desc, DDLOCK_WAIT, NULL))) {
    draw_texture(&desc);
    ts->lpVtbl->Unlock(ts, NULL);
  }
  hr = ts->lpVtbl->QueryInterface(ts, &IID_IDirect3DTexture, (void **)&tex);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3DTexture)", hr);
  tex->lpVtbl->GetHandle(tex, dev, &htex);

  /* The matrices. The camera is 5 units in front of the cube. */
  identity(&world);
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)w / (float)h, 1.0f, 20.0f);
  dev->lpVtbl->CreateMatrix(dev, &hworld);
  dev->lpVtbl->CreateMatrix(dev, &hview);
  dev->lpVtbl->CreateMatrix(dev, &hproj);
  dev->lpVtbl->SetMatrix(dev, hworld, &world);
  dev->lpVtbl->SetMatrix(dev, hview, &view);
  dev->lpVtbl->SetMatrix(dev, hproj, &proj);

  /* The execute buffer: the vertices, then the instructions. */
  memset(&ebd, 0, sizeof(ebd));
  ebd.dwSize = sizeof(ebd);
  ebd.dwFlags = D3DDEB_BUFSIZE;
  ebd.dwBufferSize = 2048;
  hr = dev->lpVtbl->CreateExecuteBuffer(dev, &ebd, &eb, NULL);
  if (FAILED(hr))
    return fail("CreateExecuteBuffer", hr);
  hr = eb->lpVtbl->Lock(eb, &ebd);
  if (FAILED(hr))
    return fail("Lock (execute buffer)", hr);
  make_cube(cube, tri);
  memcpy(ebd.lpData, cube, sizeof(cube));
  ins = p = (BYTE *)ebd.lpData + sizeof(cube);
  state(&p, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_WORLD, hworld);
  state(&p, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_VIEW, hview);
  state(&p, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_PROJECTION, hproj);
  state(&p, D3DOP_STATELIGHT, D3DLIGHTSTATE_MATERIAL, hmat);
  state(&p, D3DOP_STATELIGHT, D3DLIGHTSTATE_AMBIENT, RGBA_MAKE(50, 50, 50, 255));
  state(&p, D3DOP_STATERENDER, D3DRENDERSTATE_TEXTUREHANDLE, htex);
  state(&p, D3DOP_STATERENDER, D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
  op(&p, D3DOP_PROCESSVERTICES, sizeof(pv), 1);
  memset(&pv, 0, sizeof(pv));
  pv.dwFlags = D3DPROCESSVERTICES_TRANSFORMLIGHT;
  pv.dwCount = NVERT;
  memcpy(p, &pv, sizeof(pv));
  p += sizeof(pv);
  op(&p, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), NTRI);
  memcpy(p, tri, sizeof(tri));
  p += sizeof(tri);
  op(&p, D3DOP_EXIT, 0, 0);
  eb->lpVtbl->Unlock(eb);
  memset(&ed, 0, sizeof(ed));
  ed.dwSize = sizeof(ed);
  ed.dwVertexCount = NVERT;
  ed.dwInstructionOffset = (DWORD)sizeof(cube);
  ed.dwInstructionLength = (DWORD)(p - ins);
  hr = eb->lpVtbl->SetExecuteData(eb, &ed);
  if (FAILED(hr))
    return fail("SetExecuteData", hr);

  r.x1 = 0;
  r.y1 = 0;
  r.x2 = w;
  r.y2 = h;
  for (t = 0; !frames || t < frames; t++) {
    if (!SgfxPumpEvents(hwnd))
      break;
    if (SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    rotation(&world, 0.4f + (float)t * 0.025f, 0.6f + (float)t * 0.011f);
    dev->lpVtbl->SetMatrix(dev, hworld, &world);
    if (FAILED(dev->lpVtbl->BeginScene(dev)))
      break;
    vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET);
    hr = dev->lpVtbl->Execute(dev, eb, vp, D3DEXECUTE_CLIPPED);
    dev->lpVtbl->EndScene(dev);
    if (FAILED(hr))
      return fail("Execute", hr);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  eb->lpVtbl->Release(eb);
  dev->lpVtbl->DeleteMatrix(dev, hworld);
  dev->lpVtbl->DeleteMatrix(dev, hview);
  dev->lpVtbl->DeleteMatrix(dev, hproj);
  tex->lpVtbl->Release(tex);
  ts->lpVtbl->Release(ts);
  light->lpVtbl->Release(light);
  mat->lpVtbl->Release(mat);
  bg->lpVtbl->Release(bg);
  vp->lpVtbl->Release(vp);
  dev->lpVtbl->Release(dev);
  d3d->lpVtbl->Release(d3d);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d3dexec: %d frames\n", t);
  return 0;
}
