/* d3d_test.c - tests of softgfx Direct3D with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <d3d.h>
#include <softgfx.h>

#include "harness.h"

#define RT 64

static int device_count;

/* Gives 1 when the two GUIDs are equal. */
static int same_guid(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Counts the devices and checks their descriptions. */
static HRESULT WINAPI count_devices(GUID FAR *guid, LPSTR desc, LPSTR name, LPD3DDEVICEDESC hw,
                                    LPD3DDEVICEDESC hel, LPVOID ctx) {
  (void)desc;
  (void)name;
  (void)ctx;
  CHECK(guid != NULL);
  CHECK(hel->dcmColorModel == D3DCOLOR_RGB);
  CHECK(hel->dwDeviceRenderBitDepth & DDBD_16);
  if (same_guid(guid, &IID_IDirect3DHALDevice))
    CHECK(hw->dcmColorModel == D3DCOLOR_RGB);
  device_count++;
  return DDENUMRET_OK;
}

static int format_count;

/* Counts the texture formats. */
static HRESULT WINAPI count_formats(LPDDSURFACEDESC d, LPVOID ctx) {
  (void)ctx;
  CHECK(d->ddsCaps.dwCaps & DDSCAPS_TEXTURE);
  format_count++;
  return DDENUMRET_OK;
}

/* Makes a surface of w x h with caps (in the mode format when pf is
 * NULL). */
static LPDIRECTDRAWSURFACE surface(LPDIRECTDRAW dd, int w, int h, DWORD caps,
                                   const DDPIXELFORMAT *pf) {
  DDSURFACEDESC d;
  LPDIRECTDRAWSURFACE s = NULL;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  d.ddsCaps.dwCaps = caps;
  d.dwWidth = (DWORD)w;
  d.dwHeight = (DWORD)h;
  if (pf) {
    d.dwFlags |= DDSD_PIXELFORMAT;
    d.ddpfPixelFormat = *pf;
  }
  if (caps & DDSCAPS_ZBUFFER) {
    d.dwFlags |= DDSD_ZBUFFERBITDEPTH;
    d.dwZBufferBitDepth = 16;
  }
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &s, NULL) == DD_OK);
  return s;
}

/* Gives the 16-bit pixel (x, y) of a surface. */
static unsigned pixel(LPDIRECTDRAWSURFACE s, int x, int y) {
  DDSURFACEDESC d;
  unsigned v;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (s->lpVtbl->Lock(s, NULL, &d, DDLOCK_WAIT, NULL) != DD_OK)
    return 0xDEAD;
  v = ((const uint16_t *)(const void *)((const BYTE *)d.lpSurface + (long)y * d.lPitch))[x];
  s->lpVtbl->Unlock(s, NULL);
  return v;
}

/* Changes the 16-bit pixel (x, y) of a surface. */
static void set_pixel(LPDIRECTDRAWSURFACE s, int x, int y, unsigned v) {
  DDSURFACEDESC d;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (s->lpVtbl->Lock(s, NULL, &d, DDLOCK_WAIT, NULL) != DD_OK)
    return;
  ((uint16_t *)(void *)((BYTE *)d.lpSurface + (long)y * d.lPitch))[x] = (uint16_t)v;
  s->lpVtbl->Unlock(s, NULL);
}

/* Sets a screen vertex. */
static void tl(D3DTLVERTEX *v, float x, float y, float z, D3DCOLOR c, float u, float t) {
  memset(v, 0, sizeof(*v));
  v->sx = x;
  v->sy = y;
  v->sz = z;
  v->rhw = 1.0f;
  v->color = c;
  v->specular = 0xFF000000UL;
  v->tu = u;
  v->tv = t;
}

/* Draws a screen rectangle with two triangles, clockwise on the
 * screen. */
static HRESULT rect(LPDIRECT3DDEVICE2 dev, float x0, float y0, float x1, float y1, float z,
                    D3DCOLOR c) {
  D3DTLVERTEX v[4];
  tl(&v[0], x0, y0, z, c, 0, 0);
  tl(&v[1], x1, y0, z, c, 1, 0);
  tl(&v[2], x0, y1, z, c, 0, 1);
  tl(&v[3], x1, y1, z, c, 1, 1);
  return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, v, 4, 0);
}

/* Tests the devices, clears, screen vertices, culling, the depth buffer
 * and flat shading. */
static void test_draw(LPDIRECTDRAW dd) {
  LPDIRECT3D2 d3d;
  LPDIRECT3DDEVICE2 dev;
  LPDIRECT3DVIEWPORT2 vp;
  LPDIRECT3DMATERIAL2 mat;
  LPDIRECTDRAWSURFACE rt, z, got;
  D3DFINDDEVICESEARCH search;
  D3DFINDDEVICERESULT found;
  D3DDEVICEDESC hw, hel;
  D3DVIEWPORT2 v;
  D3DMATERIAL m;
  D3DMATERIALHANDLE h;
  D3DRECT r;
  D3DTLVERTEX t[3];
  DDSCAPS caps;
  DWORD val;

  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D2, (void **)&d3d) == DD_OK);
  if (!d3d)
    return;
  device_count = 0;
  CHECK(d3d->lpVtbl->EnumDevices(d3d, count_devices, NULL) == D3D_OK);
  CHECK(device_count == 2);
  memset(&search, 0, sizeof(search));
  search.dwSize = sizeof(search);
  search.dwFlags = D3DFDS_HARDWARE;
  search.bHardware = TRUE;
  memset(&found, 0, sizeof(found));
  found.dwSize = sizeof(found);
  CHECK(d3d->lpVtbl->FindDevice(d3d, &search, &found) == D3D_OK);
  CHECK(same_guid(&found.guid, &IID_IDirect3DHALDevice));

  rt = surface(dd, RT, RT, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE, NULL);
  z = surface(dd, RT, RT, DDSCAPS_ZBUFFER, NULL);
  CHECK(rt->lpVtbl->AddAttachedSurface(rt, z) == DD_OK);
  caps.dwCaps = DDSCAPS_ZBUFFER;
  CHECK(rt->lpVtbl->GetAttachedSurface(rt, &caps, &got) == DD_OK && got == z);
  if (got)
    got->lpVtbl->Release(got);

  CHECK(d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DHALDevice, rt, &dev) == D3D_OK);
  memset(&hw, 0, sizeof(hw));
  hw.dwSize = sizeof(hw);
  memset(&hel, 0, sizeof(hel));
  hel.dwSize = sizeof(hel);
  CHECK(dev->lpVtbl->GetCaps(dev, &hw, &hel) == D3D_OK);
  CHECK(hw.dwMaxTextureWidth == 1024);
  format_count = 0;
  CHECK(dev->lpVtbl->EnumTextureFormats(dev, count_formats, NULL) == D3D_OK);
  CHECK(format_count == 7);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_ZENABLE, &val) == D3D_OK && val == TRUE);

  CHECK(d3d->lpVtbl->CreateViewport(d3d, &vp, NULL) == D3D_OK);
  CHECK(dev->lpVtbl->AddViewport(dev, vp) == D3D_OK);
  memset(&v, 0, sizeof(v));
  v.dwSize = sizeof(v);
  v.dwWidth = RT;
  v.dwHeight = RT;
  v.dvClipX = -1.0f;
  v.dvClipY = 1.0f;
  v.dvClipWidth = 2.0f;
  v.dvClipHeight = 2.0f;
  v.dvMaxZ = 1.0f;
  CHECK(vp->lpVtbl->SetViewport2(vp, &v) == D3D_OK);
  CHECK(dev->lpVtbl->SetCurrentViewport(dev, vp) == D3D_OK);

  /* Clear to the blue background material. */
  CHECK(d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL) == D3D_OK);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.b = 1.0f;
  m.diffuse.a = 1.0f;
  CHECK(mat->lpVtbl->SetMaterial(mat, &m) == D3D_OK);
  CHECK(mat->lpVtbl->GetHandle(mat, dev, &h) == D3D_OK && h != 0);
  CHECK(vp->lpVtbl->SetBackground(vp, h) == D3D_OK);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = RT;
  r.y2 = RT;
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 0, 0) == 0x001F);
  CHECK(pixel(rt, RT - 1, RT - 1) == 0x001F);

  /* A red rectangle (clockwise: drawn) and a green triangle
   * (counterclockwise: culled). */
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(rect(dev, 0, 0, 32, 32, 0.5f, 0xFFFF0000UL) == D3D_OK);
  tl(&t[0], 32, 32, 0.5f, 0xFF00FF00UL, 0, 0);
  tl(&t[1], 32, 64, 0.5f, 0xFF00FF00UL, 0, 0);
  tl(&t[2], 64, 32, 0.5f, 0xFF00FF00UL, 0, 0);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, t, 3, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800);
  CHECK(pixel(rt, 31, 31) == 0xF800);
  CHECK(pixel(rt, 33, 5) == 0x001F);
  CHECK(pixel(rt, 36, 36) == 0x001F);

  /* With no culling, the green triangle is drawn. */
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, t, 3, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 36, 36) == 0x07E0);

  /* The depth buffer: the near rectangle stays in front. */
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_ZBUFFER) == D3D_OK);
  CHECK(rect(dev, 0, 32, 32, 64, 0.2f, 0xFFFFFFFFUL) == D3D_OK);
  CHECK(rect(dev, 0, 32, 32, 64, 0.8f, 0xFFFF0000UL) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 10, 40) == 0xFFFF);

  /* A pixel that the program writes stays after the next draw. */
  set_pixel(rt, 63, 0, 0x1234);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(rect(dev, 0, 0, 4, 4, 0.0f, 0xFF00FF00UL) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 63, 0) == 0x1234);
  CHECK(pixel(rt, 1, 1) == 0x07E0);

  /* Flat shading uses the first vertex. */
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_SHADEMODE, D3DSHADE_FLAT) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_ZENABLE, FALSE) == D3D_OK);
  tl(&t[0], 40, 40, 0.5f, 0xFFFFFFFFUL, 0, 0);
  tl(&t[1], 63, 40, 0.5f, 0xFFFF0000UL, 0, 0);
  tl(&t[2], 40, 63, 0.5f, 0xFF00FF00UL, 0, 0);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, t, 3, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 50, 42) == 0xFFFF);
  CHECK(pixel(rt, 42, 50) == 0xFFFF);

  /* Errors. */
  CHECK(dev->lpVtbl->EndScene(dev) == D3DERR_SCENE_NOT_IN_SCENE);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, (D3DPRIMITIVETYPE)9, D3DVT_TLVERTEX, t, 3, 0) ==
        D3DERR_INVALIDPRIMITIVETYPE);

  CHECK(mat->lpVtbl->Release(mat) == 0);
  CHECK(dev->lpVtbl->DeleteViewport(dev, vp) == D3D_OK);
  CHECK(vp->lpVtbl->Release(vp) == 0);
  CHECK(dev->lpVtbl->Release(dev) == 0);
  z->lpVtbl->Release(z);
  CHECK(rt->lpVtbl->Release(rt) == 0);
  CHECK(d3d->lpVtbl->Release(d3d) == 0);
}

/* Tests the transforms, the lights and the textures. */
static void test_pipeline(LPDIRECTDRAW dd) {
  LPDIRECT3D2 d3d;
  LPDIRECT3DDEVICE2 dev;
  LPDIRECT3DVIEWPORT2 vp;
  LPDIRECT3DMATERIAL2 mat;
  LPDIRECT3DLIGHT light;
  LPDIRECT3DTEXTURE2 tex;
  LPDIRECTDRAWSURFACE rt, ts;
  D3DVIEWPORT v1;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATERIALHANDLE mh;
  D3DTEXTUREHANDLE th;
  D3DVERTEX q[4];
  D3DLVERTEX lq[4];
  D3DTLVERTEX tq[4];
  D3DMATRIX id;
  D3DRECT r;
  DDPIXELFORMAT pf;
  DDCOLORKEY key;
  D3DSTATS st;
  WORD idx[6] = {0, 1, 2, 2, 1, 3};
  unsigned p;
  int i;

  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D2, (void **)&d3d) == DD_OK);
  if (!d3d)
    return;
  rt = surface(dd, RT, RT, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE, NULL);
  CHECK(d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DRGBDevice, rt, &dev) == D3D_OK);
  CHECK(d3d->lpVtbl->CreateViewport(d3d, &vp, NULL) == D3D_OK);
  CHECK(dev->lpVtbl->AddViewport(dev, vp) == D3D_OK);
  memset(&v1, 0, sizeof(v1));
  v1.dwSize = sizeof(v1);
  v1.dwWidth = RT;
  v1.dwHeight = RT;
  v1.dvScaleX = RT / 2;
  v1.dvScaleY = RT / 2;
  v1.dvMaxX = 1.0f;
  v1.dvMaxY = 1.0f;
  v1.dvMaxZ = 1.0f;
  CHECK(vp->lpVtbl->SetViewport(vp, &v1) == D3D_OK);
  CHECK(dev->lpVtbl->SetCurrentViewport(dev, vp) == D3D_OK);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = RT;
  r.y2 = RT;

  /* A white lit square in front of the camera, with a light that
   * points into the screen (+z). The identity transforms give clip
   * coordinates; z = 0.5 is in the clip volume. */
  CHECK(d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL) == D3D_OK);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  CHECK(mat->lpVtbl->SetMaterial(mat, &m) == D3D_OK);
  CHECK(mat->lpVtbl->GetHandle(mat, dev, &mh) == D3D_OK);
  CHECK(dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_MATERIAL, mh) == D3D_OK);
  CHECK(d3d->lpVtbl->CreateLight(d3d, &light, NULL) == D3D_OK);
  memset(&l, 0, sizeof(l));
  l.dwSize = sizeof(l);
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvColor.r = 1.0f;
  l.dcvColor.g = 0.0f;
  l.dcvColor.b = 0.0f;
  l.dvDirection.z = 1.0f;
  CHECK(light->lpVtbl->SetLight(light, &l) == D3D_OK);
  CHECK(vp->lpVtbl->AddLight(vp, light) == D3D_OK);
  CHECK(vp->lpVtbl->AddLight(vp, light) == D3DERR_LIGHTHASVIEWPORT);
  for (i = 0; i < 4; i++) {
    memset(&q[i], 0, sizeof(q[i]));
    q[i].x = (i & 1) ? 0.5f : -0.5f;
    q[i].y = (i & 2) ? -0.5f : 0.5f;
    q[i].z = 0.5f;
    q[i].nz = -1.0f;
  }
  memset(&id, 0, sizeof(id));
  id._11 = id._22 = id._33 = id._44 = 1.0f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &id) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET) == D3D_OK);
  CHECK(dev->lpVtbl->DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, D3DVT_VERTEX, q, 4, idx, 6,
                                          0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  /* The square is the center half of the target, lit red. */
  CHECK(pixel(rt, 32, 32) == 0xF800);
  CHECK(pixel(rt, 20, 20) == 0xF800);
  CHECK(pixel(rt, 10, 10) == 0x0000);

  /* A world translation moves the square right by a quarter. */
  id._41 = 0.5f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &id) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET) == D3D_OK);
  CHECK(dev->lpVtbl->Begin(dev, D3DPT_TRIANGLESTRIP, D3DVT_VERTEX, 0) == D3D_OK);
  for (i = 0; i < 4; i++)
    CHECK(dev->lpVtbl->Vertex(dev, &q[i]) == D3D_OK);
  CHECK(dev->lpVtbl->End(dev, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 20, 32) == 0x0000);
  CHECK(pixel(rt, 40, 32) == 0xF800);

  /* Lit vertices: the colors of the vertices, not lit. */
  for (i = 0; i < 4; i++) {
    memset(&lq[i], 0, sizeof(lq[i]));
    lq[i].x = (i & 1) ? 1.0f : -1.0f;
    lq[i].y = (i & 2) ? -1.0f : 1.0f;
    lq[i].z = 0.5f;
    lq[i].color = 0xFF00FF00UL;
  }
  id._41 = 0.0f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &id) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX, lq, 4, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x07E0);
  CHECK(pixel(rt, 60, 60) == 0x07E0);

  /* A 2 x 2 texture of 5-6-5: red, green / blue, white. */
  memset(&pf, 0, sizeof(pf));
  pf.dwSize = sizeof(pf);
  pf.dwFlags = DDPF_RGB;
  pf.dwRGBBitCount = 16;
  pf.dwRBitMask = 0xF800;
  pf.dwGBitMask = 0x07E0;
  pf.dwBBitMask = 0x001F;
  ts = surface(dd, 2, 2, DDSCAPS_TEXTURE, &pf);
  set_pixel(ts, 0, 0, 0xF800);
  set_pixel(ts, 1, 0, 0x07E0);
  set_pixel(ts, 0, 1, 0x001F);
  set_pixel(ts, 1, 1, 0xFFFF);
  CHECK(ts->lpVtbl->QueryInterface(ts, &IID_IDirect3DTexture2, (void **)&tex) == DD_OK);
  CHECK(tex->lpVtbl->GetHandle(tex, dev, &th) == D3D_OK && th != 0);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREHANDLE, th) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_DECAL) ==
        D3D_OK);
  tl(&tq[0], 0, 0, 0.5f, 0xFF000000UL, 0, 0);
  tl(&tq[1], RT, 0, 0.5f, 0xFF000000UL, 1, 0);
  tl(&tq[2], 0, RT, 0.5f, 0xFF000000UL, 0, 1);
  tl(&tq[3], RT, RT, 0.5f, 0xFF000000UL, 1, 1);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, tq, 4, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xF800);
  CHECK(pixel(rt, 50, 10) == 0x07E0);
  CHECK(pixel(rt, 10, 50) == 0x001F);
  CHECK(pixel(rt, 50, 50) == 0xFFFF);

  /* A change of the texture pixels is used at the next draw. With the
   * color key on, the white texel is transparent. */
  set_pixel(ts, 0, 0, 0xFFE0);
  key.dwColorSpaceLowValue = 0xFFFF;
  key.dwColorSpaceHighValue = 0xFFFF;
  CHECK(ts->lpVtbl->SetColorKey(ts, DDCKEY_SRCBLT, &key) == DD_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_COLORKEYENABLE, TRUE) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, tq, 4, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xFFE0);
  CHECK(pixel(rt, 50, 50) == 0x0000);

  /* Vertex fog: specular alpha 0 is full fog. */
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREHANDLE, 0) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_FOGENABLE, TRUE) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_FOGCOLOR, 0x0000FFUL) == D3D_OK);
  for (i = 0; i < 4; i++)
    tq[i].specular = 0;
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DVT_TLVERTEX, tq, 4, 0) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  p = pixel(rt, 30, 30);
  CHECK(p == 0x001F);

  memset(&st, 0, sizeof(st));
  st.dwSize = sizeof(st);
  CHECK(dev->lpVtbl->GetStats(dev, &st) == D3D_OK && st.dwTrianglesDrawn >= 10);

  CHECK(tex->lpVtbl->Release(tex) == 1);
  CHECK(ts->lpVtbl->Release(ts) == 0);
  CHECK(light->lpVtbl->Release(light) == 1);
  CHECK(mat->lpVtbl->Release(mat) == 0);
  CHECK(vp->lpVtbl->Release(vp) == 1);
  CHECK(dev->lpVtbl->Release(dev) == 0);
  CHECK(rt->lpVtbl->Release(rt) == 0);
  CHECK(d3d->lpVtbl->Release(d3d) == 0);
}

int main(void) {
  HWND hwnd = SgfxCreateWindow("d3d test", 320, 200);
  LPDIRECTDRAW dd = NULL;
  CHECK(hwnd != NULL);
  if (hwnd) {
    CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
    CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
    CHECK(dd->lpVtbl->SetDisplayMode(dd, 320, 200, 16) == DD_OK);
    test_draw(dd);
    test_pipeline(dd);
    CHECK(dd->lpVtbl->Release(dd) == 0);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("d3d");
}
