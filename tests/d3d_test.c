/* d3d_test.c - tests of softgfx Direct3D with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stddef.h>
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

/* Writes the instructions of an execute buffer. */
typedef struct writer {
  BYTE *base;
  BYTE *p;
} writer;

/* Writes an instruction header with count items of size bytes. */
static void op(writer *w, BYTE opcode, BYTE size, WORD count) {
  D3DINSTRUCTION i;
  i.bOpcode = opcode;
  i.bSize = size;
  i.wCount = count;
  memcpy(w->p, &i, sizeof(i));
  w->p += sizeof(i);
}

/* Writes size bytes of data. */
static void put(writer *w, const void *data, size_t size) {
  memcpy(w->p, data, size);
  w->p += size;
}

/* Writes one state instruction (D3DOP_STATETRANSFORM, D3DOP_STATELIGHT
 * or D3DOP_STATERENDER). */
static void state(writer *w, BYTE opcode, DWORD type, DWORD value) {
  DWORD st[2];
  st[0] = type;
  st[1] = value;
  op(w, opcode, sizeof(D3DSTATE), 1);
  put(w, st, sizeof(st));
}

/* Writes one D3DOP_PROCESSVERTICES item. */
static void process(writer *w, DWORD flags, WORD start, WORD dest, DWORD count) {
  D3DPROCESSVERTICES pv;
  memset(&pv, 0, sizeof(pv));
  pv.dwFlags = flags;
  pv.wStart = start;
  pv.wDest = dest;
  pv.dwCount = count;
  op(w, D3DOP_PROCESSVERTICES, sizeof(pv), 1);
  put(w, &pv, sizeof(pv));
}

/* Writes the two triangles of the square 0, 1, 2, 3 (clockwise on the
 * screen). */
static void square(writer *w) {
  D3DTRIANGLE t[2];
  memset(t, 0, sizeof(t));
  t[0].v1 = 0;
  t[0].v2 = 1;
  t[0].v3 = 2;
  t[0].wFlags = D3DTRIFLAG_START;
  t[1].v1 = 2;
  t[1].v2 = 1;
  t[1].v3 = 3;
  t[1].wFlags = D3DTRIFLAG_ODD;
  op(w, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), 2);
  put(w, t, sizeof(t));
}

/* Writes D3DOP_EXIT and gives the length of the instructions. */
static DWORD finish(writer *w) {
  op(w, D3DOP_EXIT, 0, 0);
  return (DWORD)(w->p - w->base);
}

/* Sets the execute data of eb: count vertices at offset 0, then the
 * instructions at ioff with the length ilen. */
static HRESULT set_data(LPDIRECT3DEXECUTEBUFFER eb, DWORD count, DWORD ioff, DWORD ilen) {
  D3DEXECUTEDATA ed;
  memset(&ed, 0, sizeof(ed));
  ed.dwSize = sizeof(ed);
  ed.dwVertexOffset = 0;
  ed.dwVertexCount = count;
  ed.dwInstructionOffset = ioff;
  ed.dwInstructionLength = ilen;
  return eb->lpVtbl->SetExecuteData(eb, &ed);
}

/* Locks eb and gives its memory, or NULL. */
static BYTE *lock(LPDIRECT3DEXECUTEBUFFER eb) {
  D3DEXECUTEBUFFERDESC d;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (eb->lpVtbl->Lock(eb, &d) != D3D_OK)
    return NULL;
  CHECK(d.dwBufferSize == 4096);
  return (BYTE *)d.lpData;
}

/* Clears the target of vp with its background material. */
static void clear1(LPDIRECT3DVIEWPORT vp) {
  D3DRECT r;
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = RT;
  r.y2 = RT;
  CHECK(vp->lpVtbl->Clear(vp, 1, &r, D3DCLEAR_TARGET) == D3D_OK);
}

/* Tests the interfaces of DirectX 3 and the execute buffers: the device
 * of a surface, the matrix handles, the states, the transform and
 * lighting of the vertices, the draw instructions, the status and the
 * branches. */
static void test_execute(LPDIRECTDRAW dd) {
  LPDIRECT3D d3d, d3d_back = NULL;
  LPDIRECT3DDEVICE dev = NULL;
  LPDIRECT3DVIEWPORT vp, vp_next = NULL;
  LPDIRECT3DMATERIAL mat, bg;
  LPDIRECT3DLIGHT light;
  LPDIRECT3DEXECUTEBUFFER eb, eb2;
  LPDIRECT3DTEXTURE tex = NULL;
  LPDIRECTDRAWSURFACE rt, ts;
  D3DEXECUTEBUFFERDESC ebd;
  D3DEXECUTEDATA ed;
  D3DVIEWPORT v1;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATERIALHANDLE mh, bgh;
  D3DTEXTUREHANDLE th;
  D3DMATRIXHANDLE hw, hv, hp, hs;
  D3DMATRIX id, sc, got;
  D3DVERTEX q[4];
  D3DTLVERTEX tq[4];
  D3DSTATUS st;
  D3DBRANCH br;
  D3DMATRIXMULTIPLY mm;
  writer w;
  BYTE *data;
  DWORD ilen;
  int i;

  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D, (void **)&d3d) == DD_OK);
  if (!d3d)
    return;
  rt = surface(dd, RT, RT, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE, NULL);

  /* DirectX 3 gets the device from the surface. */
  CHECK(rt->lpVtbl->QueryInterface(rt, &IID_IDirect3DRGBDevice, (void **)&dev) == DD_OK);
  if (!dev)
    return;
  CHECK(dev->lpVtbl->GetDirect3D(dev, &d3d_back) == D3D_OK && d3d_back != NULL);
  if (d3d_back)
    d3d_back->lpVtbl->Release(d3d_back);

  CHECK(d3d->lpVtbl->CreateViewport(d3d, &vp, NULL) == D3D_OK);
  CHECK(dev->lpVtbl->AddViewport(dev, vp) == D3D_OK);
  CHECK(dev->lpVtbl->NextViewport(dev, NULL, &vp_next, D3DNEXT_HEAD) == D3D_OK);
  CHECK(vp_next == vp);
  if (vp_next)
    vp_next->lpVtbl->Release(vp_next);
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

  /* A blue background and a white material. */
  CHECK(d3d->lpVtbl->CreateMaterial(d3d, &bg, NULL) == D3D_OK);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.b = m.diffuse.a = 1.0f;
  CHECK(bg->lpVtbl->SetMaterial(bg, &m) == D3D_OK);
  CHECK(bg->lpVtbl->GetHandle(bg, dev, &bgh) == D3D_OK);
  CHECK(vp->lpVtbl->SetBackground(vp, bgh) == D3D_OK);
  CHECK(d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL) == D3D_OK);
  m.diffuse.r = m.diffuse.g = 1.0f;
  CHECK(mat->lpVtbl->SetMaterial(mat, &m) == D3D_OK);
  CHECK(mat->lpVtbl->GetHandle(mat, dev, &mh) == D3D_OK);
  CHECK(mat->lpVtbl->Reserve(mat) == D3D_OK);
  CHECK(mat->lpVtbl->Unreserve(mat) == D3D_OK);

  /* A red light that points into the screen. */
  CHECK(d3d->lpVtbl->CreateLight(d3d, &light, NULL) == D3D_OK);
  memset(&l, 0, sizeof(l));
  l.dwSize = sizeof(l);
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvColor.r = 1.0f;
  l.dvDirection.z = 1.0f;
  CHECK(light->lpVtbl->SetLight(light, &l) == D3D_OK);
  CHECK(vp->lpVtbl->AddLight(vp, light) == D3D_OK);

  /* The matrix handles. */
  memset(&id, 0, sizeof(id));
  id._11 = id._22 = id._33 = id._44 = 1.0f;
  sc = id;
  sc._11 = sc._22 = 0.5f;
  CHECK(dev->lpVtbl->CreateMatrix(dev, &hw) == D3D_OK);
  CHECK(dev->lpVtbl->CreateMatrix(dev, &hv) == D3D_OK);
  CHECK(dev->lpVtbl->CreateMatrix(dev, &hp) == D3D_OK);
  CHECK(dev->lpVtbl->CreateMatrix(dev, &hs) == D3D_OK);
  CHECK(hw && hv && hp && hs && hw != hv);
  CHECK(dev->lpVtbl->SetMatrix(dev, hw, &id) == D3D_OK);
  CHECK(dev->lpVtbl->SetMatrix(dev, hv, &id) == D3D_OK);
  CHECK(dev->lpVtbl->SetMatrix(dev, hp, &id) == D3D_OK);
  CHECK(dev->lpVtbl->SetMatrix(dev, hs, &sc) == D3D_OK);
  CHECK(dev->lpVtbl->GetMatrix(dev, hs, &got) == D3D_OK && got._11 == 0.5f && got._44 == 1.0f);
  CHECK(dev->lpVtbl->GetMatrix(dev, 999, &got) == DDERR_INVALIDPARAMS);

  memset(&ebd, 0, sizeof(ebd));
  ebd.dwSize = sizeof(ebd);
  ebd.dwFlags = D3DDEB_BUFSIZE;
  ebd.dwBufferSize = 4096;
  CHECK(dev->lpVtbl->CreateExecuteBuffer(dev, &ebd, &eb, NULL) == D3D_OK);
  CHECK(dev->lpVtbl->CreateExecuteBuffer(dev, &ebd, &eb2, NULL) == D3D_OK);

  /* 1. Screen vertices: D3DPROCESSVERTICES_COPY and two triangles. */
  data = lock(eb);
  CHECK(data != NULL);
  CHECK(lock(eb) == NULL);
  tl(&tq[0], 16, 16, 0.5f, 0xFF00FF00UL, 0, 0);
  tl(&tq[1], 48, 16, 0.5f, 0xFF00FF00UL, 1, 0);
  tl(&tq[2], 16, 48, 0.5f, 0xFF00FF00UL, 0, 1);
  tl(&tq[3], 48, 48, 0.5f, 0xFF00FF00UL, 1, 1);
  memcpy(data, tq, sizeof(tq));
  w.base = w.p = data + 256;
  process(&w, D3DPROCESSVERTICES_COPY, 0, 0, 4);
  square(&w);
  ilen = finish(&w);
  CHECK(eb->lpVtbl->Unlock(eb) == D3D_OK);
  CHECK(eb->lpVtbl->Unlock(eb) == D3DERR_EXECUTE_NOT_LOCKED);
  CHECK(set_data(eb, 4, 256, 5000) == DDERR_INVALIDPARAMS);
  CHECK(set_data(eb, 200, 256, ilen) == DDERR_INVALIDPARAMS);
  CHECK(set_data(eb, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  clear1(vp);
  CHECK(dev->lpVtbl->Execute(dev, eb, vp, D3DEXECUTE_CLIPPED) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 32, 32) == 0x07E0);
  CHECK(pixel(rt, 8, 8) == 0x001F);

  /* 2. Model vertices: the matrix states, the material, D3DOP_
   * PROCESSVERTICES with lighting and a matrix multiply. The square is
   * from -0.5 to 0.5 and the normals point to the camera (-z). */
  data = lock(eb);
  for (i = 0; i < 4; i++) {
    memset(&q[i], 0, sizeof(q[i]));
    q[i].x = (i & 1) ? 0.5f : -0.5f;
    q[i].y = (i & 2) ? -0.5f : 0.5f;
    q[i].z = 0.5f;
    q[i].nz = -1.0f;
  }
  memcpy(data, q, sizeof(q));
  w.base = w.p = data + 256;
  state(&w, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_WORLD, hw);
  state(&w, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_VIEW, hv);
  state(&w, D3DOP_STATETRANSFORM, D3DTRANSFORMSTATE_PROJECTION, hp);
  state(&w, D3DOP_STATELIGHT, D3DLIGHTSTATE_MATERIAL, mh);
  state(&w, D3DOP_STATERENDER, D3DRENDERSTATE_ZENABLE, FALSE);
  st.dwFlags = D3DSETSTATUS_ALL;
  st.dwStatus = 0;
  st.drExtent.x1 = st.drExtent.y1 = st.drExtent.x2 = st.drExtent.y2 = 0;
  op(&w, D3DOP_SETSTATUS, sizeof(st), 1);
  put(&w, &st, sizeof(st));
  process(&w, D3DPROCESSVERTICES_TRANSFORMLIGHT | D3DPROCESSVERTICES_UPDATEEXTENTS, 0, 0, 4);
  square(&w);
  ilen = finish(&w);
  CHECK(dev->lpVtbl->Execute(dev, eb, vp, D3DEXECUTE_CLIPPED) == D3DERR_EXECUTE_LOCKED);
  CHECK(eb->lpVtbl->Unlock(eb) == D3D_OK);
  CHECK(set_data(eb, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  clear1(vp);
  CHECK(dev->lpVtbl->Execute(dev, eb, vp, D3DEXECUTE_CLIPPED) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 32, 32) == 0xF800);
  CHECK(pixel(rt, 20, 20) == 0xF800);
  CHECK(pixel(rt, 8, 8) == 0x001F);
  memset(&ed, 0, sizeof(ed));
  ed.dwSize = sizeof(ed);
  CHECK(eb->lpVtbl->GetExecuteData(eb, &ed) == D3D_OK);
  CHECK((ed.dsStatus.dwStatus & D3DSTATUS_CLIPUNIONALL) == 0);
  CHECK(ed.dsStatus.drExtent.x1 == 16 && ed.dsStatus.drExtent.y1 == 16);
  CHECK(ed.dsStatus.drExtent.x2 == 49 && ed.dsStatus.drExtent.y2 == 49);

  /* 3. The world matrix becomes scale x world (a quarter of the screen
   * from 24 to 40). */
  data = lock(eb2);
  memcpy(data, q, sizeof(q));
  w.base = w.p = data + 256;
  mm.hDestMatrix = hw;
  mm.hSrcMatrix1 = hs;
  mm.hSrcMatrix2 = hw;
  op(&w, D3DOP_MATRIXMULTIPLY, sizeof(mm), 1);
  put(&w, &mm, sizeof(mm));
  process(&w, D3DPROCESSVERTICES_TRANSFORMLIGHT, 0, 0, 4);
  square(&w);
  ilen = finish(&w);
  CHECK(eb2->lpVtbl->Unlock(eb2) == D3D_OK);
  CHECK(set_data(eb2, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  clear1(vp);
  CHECK(dev->lpVtbl->Execute(dev, eb2, vp, D3DEXECUTE_CLIPPED) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 32, 32) == 0xF800);
  CHECK(pixel(rt, 20, 20) == 0x001F);
  CHECK(dev->lpVtbl->GetMatrix(dev, hw, &got) == D3D_OK && got._11 == 0.5f);

  /* 4. A branch that is always taken jumps over the draw. */
  data = lock(eb2);
  w.base = w.p = data + 256;
  process(&w, D3DPROCESSVERTICES_TRANSFORMLIGHT, 0, 0, 4);
  memset(&br, 0, sizeof(br));
  br.dwMask = 0;
  br.dwValue = 0;
  br.dwOffset = sizeof(D3DINSTRUCTION) + sizeof(br) + sizeof(D3DINSTRUCTION) +
                2 * sizeof(D3DTRIANGLE);
  op(&w, D3DOP_BRANCHFORWARD, sizeof(br), 1);
  put(&w, &br, sizeof(br));
  square(&w);
  ilen = finish(&w);
  CHECK(eb2->lpVtbl->Unlock(eb2) == D3D_OK);
  CHECK(set_data(eb2, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  clear1(vp);
  CHECK(dev->lpVtbl->Execute(dev, eb2, vp, D3DEXECUTE_CLIPPED) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 32, 32) == 0x001F);

  /* 5. An unknown instruction and a bad vertex range fail. */
  data = lock(eb2);
  w.base = w.p = data + 256;
  op(&w, 99, 0, 0);
  ilen = finish(&w);
  CHECK(eb2->lpVtbl->Unlock(eb2) == D3D_OK);
  CHECK(set_data(eb2, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->Execute(dev, eb2, vp, D3DEXECUTE_CLIPPED) == D3DERR_EXECUTE_FAILED);
  data = lock(eb2);
  w.base = w.p = data + 256;
  process(&w, D3DPROCESSVERTICES_TRANSFORM, 2, 0, 4);
  ilen = finish(&w);
  CHECK(eb2->lpVtbl->Unlock(eb2) == D3D_OK);
  CHECK(set_data(eb2, 4, 256, ilen) == D3D_OK);
  CHECK(dev->lpVtbl->Execute(dev, eb2, vp, D3DEXECUTE_CLIPPED) == D3DERR_EXECUTE_FAILED);

  /* The texture interface of DirectX 3. */
  ts = surface(dd, 8, 8, DDSCAPS_TEXTURE, NULL);
  CHECK(ts->lpVtbl->QueryInterface(ts, &IID_IDirect3DTexture, (void **)&tex) == DD_OK);
  if (tex) {
    CHECK(tex->lpVtbl->GetHandle(tex, dev, &th) == D3D_OK && th != 0);
    CHECK(tex->lpVtbl->Unload(tex) == D3D_OK);
    tex->lpVtbl->Release(tex);
  }
  CHECK(ts->lpVtbl->Release(ts) == 0);

  CHECK(dev->lpVtbl->DeleteMatrix(dev, hs) == D3D_OK);
  CHECK(dev->lpVtbl->DeleteMatrix(dev, hs) == DDERR_INVALIDPARAMS);
  CHECK(eb->lpVtbl->Release(eb) == 0);
  CHECK(eb2->lpVtbl->Release(eb2) == 0);
  light->lpVtbl->Release(light);
  mat->lpVtbl->Release(mat);
  bg->lpVtbl->Release(bg);
  vp->lpVtbl->Release(vp);
  CHECK(dev->lpVtbl->Release(dev) == 0);
  CHECK(rt->lpVtbl->Release(rt) == 0);
  CHECK(d3d->lpVtbl->Release(d3d) == 0);
}

/* ---- DirectX 6 ---- */

static int zformat_count, stencil_formats, pf_count;

/* Counts the depth buffer formats and the formats with a stencil
 * buffer. */
static HRESULT WINAPI count_zformats(LPDDPIXELFORMAT pf, LPVOID ctx) {
  (void)ctx;
  CHECK(pf->dwFlags & DDPF_ZBUFFER);
  if (pf->dwFlags & DDPF_STENCILBUFFER) {
    CHECK(pf->dwStencilBitDepth == 8);
    stencil_formats++;
  }
  zformat_count++;
  return D3DENUMRET_OK;
}

/* Counts the texture formats of DirectX 6. */
static HRESULT WINAPI count_pformats(LPDDPIXELFORMAT pf, LPVOID ctx) {
  (void)ctx;
  CHECK(pf->dwSize == sizeof(*pf));
  pf_count++;
  return D3DENUMRET_OK;
}

/* A vertex with a screen position and a color. */
typedef struct {
  float x, y, z, rhw;
  DWORD c;
} tc_vertex;

/* A vertex with a screen position, a color and one set of texture
 * coordinates. */
typedef struct {
  float x, y, z, rhw;
  DWORD c;
  float u, v;
} tct_vertex;

#define FVF_TC (D3DFVF_XYZRHW | D3DFVF_DIFFUSE)
#define FVF_TCT (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)

/* Draws the screen rectangle (x0, y0)-(x1, y1) with the color c and
 * the vertex format FVF_TCT. */
static HRESULT rect3(LPDIRECT3DDEVICE3 dev, float x0, float y0, float x1, float y1, DWORD c) {
  tct_vertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    v[i].x = (i & 1) ? x1 : x0;
    v[i].y = (i & 2) ? y1 : y0;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].c = c;
    v[i].u = (i & 1) ? 1.0f : 0.0f;
    v[i].v = (i & 2) ? 1.0f : 0.0f;
  }
  return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, FVF_TCT, v, 4, 0);
}

/* Tests IDirect3D3, IDirect3DDevice3, the flexible vertex formats, the
 * texture stages, the stencil buffer, the vertex buffers and
 * IDirect3DViewport3. */
static void test_dx6(LPDIRECTDRAW dd) {
  LPDIRECTDRAW4 dd4 = NULL;
  LPDIRECT3D3 d3d = NULL;
  LPDIRECT3D2 d3d2 = NULL;
  LPDIRECT3DDEVICE3 dev = NULL;
  LPDIRECT3DDEVICE2 dev2 = NULL;
  LPDIRECT3DVIEWPORT3 vp = NULL, vp_got = NULL;
  LPDIRECT3DMATERIAL3 mat = NULL;
  LPDIRECT3DLIGHT light = NULL;
  LPDIRECT3DTEXTURE2 tex = NULL, tex_got = NULL;
  LPDIRECT3DVERTEXBUFFER vb = NULL, tvb = NULL;
  LPDIRECTDRAWSURFACE rt, ts;
  LPDIRECTDRAWSURFACE4 rt4 = NULL, rt_got = NULL;
  D3DDEVICEDESC hw, hel;
  D3DFINDDEVICESEARCH search;
  BYTE found_buf[sizeof(D3DFINDDEVICERESULT)];
  D3DFINDDEVICERESULT *found = (D3DFINDDEVICERESULT *)(void *)found_buf;
  D3DVIEWPORT2 v;
  D3DVERTEXBUFFERDESC vbd;
  D3DDRAWPRIMITIVESTRIDEDDATA sd;
  D3DMATERIAL m;
  D3DLIGHT l;
  D3DMATERIALHANDLE mh;
  D3DMATRIX id;
  D3DRECT r;
  DDPIXELFORMAT pf;
  D3DVECTOR centers[3];
  D3DVALUE radii[3] = {0.1f, 0.1f, 0.1f};
  DWORD vis[3], val, passes, size;
  tc_vertex tv[4];
  float pos[4][4];
  DWORD cols[4];
  struct {
    float x, y, z;
    DWORD c;
  } * cv;
  struct {
    float x, y, z;
    float nx, ny, nz;
    DWORD c;
  } nv[4];
  tc_vertex *out;
  WORD tri[3] = {0, 1, 2};
  void *p;
  int i;

  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirectDraw4, (void **)&dd4) == DD_OK);
  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirect3D3, (void **)&d3d) == DD_OK);
  if (!d3d || !dd4)
    return;
  CHECK(d3d->lpVtbl->QueryInterface(d3d, &IID_IDirect3D2, (void **)&d3d2) == DD_OK);
  if (d3d2)
    d3d2->lpVtbl->Release(d3d2);

  /* The descriptions of DirectX 6, and the shorter descriptions of
   * DirectX 5 in FindDevice. */
  zformat_count = stencil_formats = 0;
  CHECK(d3d->lpVtbl->EnumZBufferFormats(d3d, &IID_IDirect3DHALDevice, count_zformats, NULL) ==
        D3D_OK);
  CHECK(zformat_count == 3 && stencil_formats == 1);
  CHECK(d3d->lpVtbl->EnumZBufferFormats(d3d, &IID_IDirect3D3, count_zformats, NULL) ==
        DDERR_INVALIDPARAMS);
  memset(&search, 0, sizeof(search));
  search.dwSize = sizeof(search);
  memset(found_buf, 0, sizeof(found_buf));
  found->dwSize = sizeof(D3DFINDDEVICERESULT);
  CHECK(d3d->lpVtbl->FindDevice(d3d, &search, found) == D3D_OK);
  CHECK(found->ddHwDesc.wMaxTextureBlendStages == 8);
  memset(found_buf, 0, sizeof(found_buf));
  found->dwSize = (DWORD)offsetof(D3DFINDDEVICERESULT, ddHwDesc) + 2 * D3DDEVICEDESCSIZE_V2;
  CHECK(d3d->lpVtbl->FindDevice(d3d, &search, found) == D3D_OK);
  CHECK(found->ddHwDesc.dwSize == D3DDEVICEDESCSIZE_V2);
  /* The second description follows the short first one. */
  CHECK(found->ddHwDesc.dwMaxTextureRepeat == D3DDEVICEDESCSIZE_V2);
  found->dwSize = (DWORD)offsetof(D3DFINDDEVICERESULT, ddHwDesc) + 2 * D3DDEVICEDESCSIZE_V2 + 8;
  CHECK(d3d->lpVtbl->FindDevice(d3d, &search, found) == DDERR_INVALIDPARAMS);

  rt = surface(dd, RT, RT, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE, NULL);
  CHECK(rt->lpVtbl->QueryInterface(rt, &IID_IDirectDrawSurface4, (void **)&rt4) == DD_OK);
  CHECK(d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DHALDevice, rt4, &dev, NULL) == D3D_OK);
  if (!dev)
    return;
  memset(&hw, 0, sizeof(hw));
  hw.dwSize = sizeof(hw);
  memset(&hel, 0, sizeof(hel));
  hel.dwSize = sizeof(hel);
  CHECK(dev->lpVtbl->GetCaps(dev, &hw, &hel) == D3D_OK);
  CHECK(hw.wMaxTextureBlendStages == 8 && hw.wMaxSimultaneousTextures == 8);
  CHECK((hw.dwFVFCaps & D3DFVFCAPS_TEXCOORDCOUNTMASK) == 8);
  CHECK(hw.dwStencilCaps & D3DSTENCILCAPS_REPLACE);
  CHECK(hw.dwTextureOpCaps & D3DTEXOPCAPS_DOTPRODUCT3);
  pf_count = 0;
  CHECK(dev->lpVtbl->EnumTextureFormats(dev, count_pformats, NULL) == D3D_OK);
  CHECK(pf_count == 7);
  CHECK(dev->lpVtbl->GetRenderTarget(dev, &rt_got) == D3D_OK && rt_got == rt4);
  if (rt_got)
    rt_got->lpVtbl->Release(rt_got);
  CHECK(dev->lpVtbl->QueryInterface(dev, &IID_IDirect3DDevice2, (void **)&dev2) == D3D_OK);
  if (dev2)
    dev2->lpVtbl->Release(dev2);
  CHECK(dev->lpVtbl->GetLightState(dev, D3DLIGHTSTATE_COLORVERTEX, &val) == D3D_OK &&
        val == TRUE);
  CHECK(dev->lpVtbl->GetTextureStageState(dev, 0, D3DTSS_COLOROP, &val) == D3D_OK &&
        val == D3DTOP_MODULATE);
  CHECK(dev->lpVtbl->GetTextureStageState(dev, 1, D3DTSS_COLOROP, &val) == D3D_OK &&
        val == D3DTOP_DISABLE);
  CHECK(dev->lpVtbl->GetTextureStageState(dev, 1, D3DTSS_TEXCOORDINDEX, &val) == D3D_OK &&
        val == 1);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 8, D3DTSS_COLOROP, 0) == DDERR_INVALIDPARAMS);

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
  CHECK(dev->lpVtbl->GetCurrentViewport(dev, &vp_got) == D3D_OK && vp_got == vp);
  if (vp_got)
    vp_got->lpVtbl->Release(vp_got);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = RT;
  r.y2 = RT;

  /* Clear2 and a flexible vertex format without texture coordinates:
   * stage 0 has no texture, so the color is the diffuse color. */
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(vp->lpVtbl->Clear2(vp, 1, &r, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
                           0xFF0000FFUL, 1.0f, 0) == D3D_OK);
  for (i = 0; i < 4; i++) {
    tv[i].x = (i & 1) ? 32.0f : 0.0f;
    tv[i].y = (i & 2) ? 64.0f : 0.0f;
    tv[i].z = 0.5f;
    tv[i].rhw = 1.0f;
    tv[i].c = 0xFFFF0000UL;
  }
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, FVF_TC, tv, 4, 0) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 0, tv, 4, 0) ==
        D3DERR_INVALIDVERTEXFORMAT);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xF800);
  CHECK(pixel(rt, 50, 10) == 0x001F);

  /* A green texture in stage 0. */
  memset(&pf, 0, sizeof(pf));
  pf.dwSize = sizeof(pf);
  pf.dwFlags = DDPF_RGB;
  pf.dwRGBBitCount = 16;
  pf.dwRBitMask = 0xF800;
  pf.dwGBitMask = 0x07E0;
  pf.dwBBitMask = 0x001F;
  ts = surface(dd, 4, 4, DDSCAPS_TEXTURE, &pf);
  for (i = 0; i < 16; i++)
    set_pixel(ts, i & 3, i >> 2, 0x07E0);
  CHECK(ts->lpVtbl->QueryInterface(ts, &IID_IDirect3DTexture2, (void **)&tex) == DD_OK);
  CHECK(dev->lpVtbl->SetTexture(dev, 0, tex) == D3D_OK);
  CHECK(dev->lpVtbl->GetTexture(dev, 0, &tex_got) == D3D_OK && tex_got == tex);
  if (tex_got)
    tex_got->lpVtbl->Release(tex_got);
  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFFFFFFFFUL) == D3D_OK);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0x07E0);

  /* SELECTARG2: the diffuse color. */
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG2) == D3D_OK);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xF800);
  /* The texture factor. */
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TFACTOR) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREFACTOR, 0xFF0000FFUL) == D3D_OK);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0x001F);
  /* Two stages: the green texture, then + red (the texture factor). */
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREFACTOR, 0xFFFF0000UL) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLOROP, D3DTOP_ADD) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLORARG1, D3DTA_TFACTOR) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2) == D3D_OK);
  CHECK(dev->lpVtbl->ValidateDevice(dev, &passes) == D3D_OK && passes == 1);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFF0000FFUL) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xFFE0);
  /* softgl has 8 texture units: three stages are one pass. */
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 2, D3DTSS_COLOROP, D3DTOP_MODULATE) == D3D_OK);
  CHECK(dev->lpVtbl->ValidateDevice(dev, &passes) == D3D_OK && passes == 1);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 2, D3DTSS_COLOROP, D3DTOP_DISABLE) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 1, D3DTSS_COLOROP, D3DTOP_DISABLE) == D3D_OK);
  CHECK(dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) == D3D_OK);
  /* TEXTUREMAPBLEND of DirectX 5 sets the operations of stage 0. */
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_ADD) ==
        D3D_OK);
  CHECK(dev->lpVtbl->GetTextureStageState(dev, 0, D3DTSS_COLOROP, &val) == D3D_OK &&
        val == D3DTOP_ADD);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xFFE0);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATE) ==
        D3D_OK);
  CHECK(dev->lpVtbl->SetTexture(dev, 0, NULL) == D3D_OK);

  /* The stencil buffer: mark the left half, then draw only there. */
  CHECK(vp->lpVtbl->Clear2(vp, 1, &r, D3DCLEAR_TARGET | D3DCLEAR_STENCIL, 0xFF0000FFUL, 1.0f, 0) ==
        D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILENABLE, TRUE) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILREF, 1) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILPASS, D3DSTENCILOP_REPLACE) ==
        D3D_OK);
  CHECK(rect3(dev, 0, 0, 32, RT, 0xFFFF0000UL) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILPASS, D3DSTENCILOP_KEEP) ==
        D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILFUNC, D3DCMP_EQUAL) == D3D_OK);
  CHECK(rect3(dev, 0, 0, RT, RT, 0xFF00FF00UL) == D3D_OK);
  CHECK(dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_STENCILENABLE, FALSE) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0x07E0);
  CHECK(pixel(rt, 50, 10) == 0x001F);

  /* DrawPrimitiveStrided: the positions and the colors in two
   * arrays. */
  for (i = 0; i < 4; i++) {
    pos[i][0] = (i & 1) ? (float)RT : 0.0f;
    pos[i][1] = (i & 2) ? (float)RT : 0.0f;
    pos[i][2] = 0.5f;
    pos[i][3] = 1.0f;
    cols[i] = 0xFFFFFF00UL;
  }
  memset(&sd, 0, sizeof(sd));
  sd.position.lpvData = pos;
  sd.position.dwStride = sizeof(pos[0]);
  sd.diffuse.lpvData = cols;
  sd.diffuse.dwStride = sizeof(cols[0]);
  CHECK(dev->lpVtbl->DrawPrimitiveStrided(dev, D3DPT_TRIANGLESTRIP, FVF_TC, &sd, 4, 0) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xFFE0);
  sd.diffuse.lpvData = NULL;
  CHECK(dev->lpVtbl->DrawPrimitiveStrided(dev, D3DPT_TRIANGLESTRIP, FVF_TC, &sd, 4, 0) ==
        DDERR_INVALIDPARAMS);

  /* Begin and Vertex with a flexible vertex format. */
  for (i = 0; i < 4; i++) {
    tv[i].x = (i & 1) ? (float)RT : 0.0f;
    tv[i].y = (i & 2) ? (float)RT : 0.0f;
    tv[i].c = 0xFF00FFFFUL;
  }
  CHECK(dev->lpVtbl->Begin(dev, D3DPT_TRIANGLESTRIP, FVF_TC, 0) == D3D_OK);
  for (i = 0; i < 4; i++)
    CHECK(dev->lpVtbl->Vertex(dev, &tv[i]) == D3D_OK);
  CHECK(dev->lpVtbl->End(dev, 0) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0x07FF);

  /* A vertex buffer of untransformed vertices with the identity
   * transforms: the clip coordinates. */
  memset(&id, 0, sizeof(id));
  id._11 = id._22 = id._33 = id._44 = 1.0f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD, &id) == D3D_OK);
  memset(&vbd, 0, sizeof(vbd));
  vbd.dwSize = sizeof(vbd);
  vbd.dwFVF = D3DFVF_XYZ | D3DFVF_DIFFUSE;
  vbd.dwNumVertices = 4;
  CHECK(d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &vb, 0, NULL) == D3D_OK);
  CHECK(vb->lpVtbl->Lock(vb, DDLOCK_WAIT, &p, &size) == D3D_OK && size == 4 * 16);
  cv = p;
  for (i = 0; cv && i < 4; i++) {
    cv[i].x = (i & 1) ? 1.0f : -1.0f;
    cv[i].y = (i & 2) ? -1.0f : 1.0f;
    cv[i].z = 0.5f;
    cv[i].c = 0xFFFF00FFUL;
  }
  CHECK(dev->lpVtbl->DrawPrimitiveVB(dev, D3DPT_TRIANGLESTRIP, vb, 0, 4, 0) ==
        D3DERR_VERTEXBUFFERLOCKED);
  CHECK(vb->lpVtbl->Unlock(vb) == D3D_OK);
  CHECK(vb->lpVtbl->Unlock(vb) == D3DERR_VERTEXBUFFERUNLOCKFAILED);
  CHECK(dev->lpVtbl->DrawPrimitiveVB(dev, D3DPT_TRIANGLESTRIP, vb, 0, 4, 0) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xF81F);
  CHECK(dev->lpVtbl->DrawPrimitiveVB(dev, D3DPT_TRIANGLESTRIP, vb, 2, 4, 0) ==
        DDERR_INVALIDPARAMS);
  memset(&vbd, 0, sizeof(vbd));
  vbd.dwSize = sizeof(vbd);
  CHECK(vb->lpVtbl->GetVertexBufferDesc(vb, &vbd) == D3D_OK);
  CHECK(vbd.dwFVF == (D3DFVF_XYZ | D3DFVF_DIFFUSE) && vbd.dwNumVertices == 4);

  /* ProcessVertices to a buffer of screen vertices. */
  vbd.dwFVF = FVF_TC;
  CHECK(d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &tvb, 0, NULL) == D3D_OK);
  CHECK(tvb->lpVtbl->ProcessVertices(tvb, D3DVOP_TRANSFORM, 0, 4, vb, 0, dev, 0) == D3D_OK);
  CHECK(tvb->lpVtbl->ProcessVertices(tvb, D3DVOP_TRANSFORM, 1, 4, vb, 0, dev, 0) ==
        DDERR_INVALIDPARAMS);
  CHECK(tvb->lpVtbl->Lock(tvb, 0, &p, NULL) == D3D_OK);
  out = p;
  if (out) {
    CHECK(out[0].x == 0.0f && out[0].y == 0.0f && out[0].z == 0.5f && out[0].rhw == 1.0f);
    CHECK(out[3].x == (float)RT && out[3].y == (float)RT);
    CHECK(out[3].c == 0xFFFF00FFUL);
  }
  CHECK(tvb->lpVtbl->Unlock(tvb) == D3D_OK);
  CHECK(dev->lpVtbl->DrawIndexedPrimitiveVB(dev, D3DPT_TRIANGLELIST, tvb, tri, 3, 0) == D3D_OK);
  CHECK(tvb->lpVtbl->Optimize(tvb, dev, 0) == D3D_OK);
  CHECK(tvb->lpVtbl->Lock(tvb, 0, &p, NULL) == D3DERR_VERTEXBUFFEROPTIMIZED);

  /* A lit vertex with a diffuse color: with D3DLIGHTSTATE_COLORVERTEX,
   * the color of the vertex is the diffuse color of the material. */
  CHECK(d3d->lpVtbl->CreateMaterial(d3d, &mat, NULL) == D3D_OK);
  memset(&m, 0, sizeof(m));
  m.dwSize = sizeof(m);
  m.diffuse.r = m.diffuse.g = m.diffuse.b = m.diffuse.a = 1.0f;
  CHECK(mat->lpVtbl->SetMaterial(mat, &m) == D3D_OK);
  CHECK(mat->lpVtbl->GetHandle(mat, dev, &mh) == D3D_OK && mh != 0);
  CHECK(dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_MATERIAL, mh) == D3D_OK);
  CHECK(d3d->lpVtbl->CreateLight(d3d, &light, NULL) == D3D_OK);
  memset(&l, 0, sizeof(l));
  l.dwSize = sizeof(l);
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvColor.r = l.dcvColor.g = l.dcvColor.b = 1.0f;
  l.dvDirection.z = 1.0f;
  CHECK(light->lpVtbl->SetLight(light, &l) == D3D_OK);
  CHECK(vp->lpVtbl->AddLight(vp, light) == D3D_OK);
  for (i = 0; i < 4; i++) {
    nv[i].x = (i & 1) ? 1.0f : -1.0f;
    nv[i].y = (i & 2) ? -1.0f : 1.0f;
    nv[i].z = 0.5f;
    nv[i].nx = nv[i].ny = 0.0f;
    nv[i].nz = -1.0f;
    nv[i].c = 0xFF00FF00UL;
  }
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP,
                                   D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE, nv, 4,
                                   0) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0x07E0);
  CHECK(dev->lpVtbl->SetLightState(dev, D3DLIGHTSTATE_COLORVERTEX, FALSE) == D3D_OK);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP,
                                   D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE, nv, 4,
                                   0) == D3D_OK);
  CHECK(pixel(rt, 10, 10) == 0xFFFF);

  /* ComputeSphereVisibility with the identity transforms. */
  centers[0].x = 0.0f;
  centers[0].y = 0.0f;
  centers[0].z = 0.5f;
  centers[1] = centers[0];
  centers[1].x = 5.0f;
  centers[2] = centers[0];
  centers[2].x = 1.0f;
  CHECK(dev->lpVtbl->ComputeSphereVisibility(dev, centers, radii, 3, 0, vis) == D3D_OK);
  CHECK(vis[0] == 0);
  CHECK(vis[1] == (D3DCLIP_RIGHT | D3DSTATUS_CLIPINTERSECTIONRIGHT));
  CHECK(vis[2] == D3DCLIP_RIGHT);

  CHECK(vp->lpVtbl->DeleteLight(vp, light) == D3D_OK);
  light->lpVtbl->Release(light);
  mat->lpVtbl->Release(mat);
  tvb->lpVtbl->Release(tvb);
  vb->lpVtbl->Release(vb);
  tex->lpVtbl->Release(tex);
  ts->lpVtbl->Release(ts);
  vp->lpVtbl->Release(vp);
  CHECK(dev->lpVtbl->Release(dev) == 0);
  rt4->lpVtbl->Release(rt4);
  CHECK(rt->lpVtbl->Release(rt) == 0);
  CHECK(d3d->lpVtbl->Release(d3d) == 0);
  dd4->lpVtbl->Release(dd4);
}

/* Runs the tests. */
static int dev7_count;

/* Counts the devices of DirectX 7 and checks their descriptions. */
static HRESULT WINAPI count_devices7(LPSTR desc, LPSTR name, LPD3DDEVICEDESC7 d, LPVOID ctx) {
  (void)desc;
  (void)name;
  (void)ctx;
  CHECK(d->dwMaxActiveLights == 8 && d->wMaxUserClipPlanes == 6);
  CHECK(d->wMaxTextureBlendStages == 8);
  if (same_guid(&d->deviceGUID, &IID_IDirect3DTnLHalDevice))
    CHECK(d->dwDevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT);
  dev7_count++;
  return D3DENUMRET_OK;
}

/* A vertex with a position and a color. */
typedef struct {
  float x, y, z;
  DWORD c;
} pc_vertex;

/* A vertex with a position, a normal and a color. */
typedef struct {
  float x, y, z;
  float nx, ny, nz;
  DWORD c;
} pnc_vertex;

/* A vertex with a position, one blend weight and a color. */
typedef struct {
  float x, y, z, b;
  DWORD c;
} pbc_vertex;

/* A vertex with a position, a color and texture coordinates. */
typedef struct {
  float x, y, z;
  DWORD c;
  float u, v;
} pct_vertex;

/* Gives the x and y of the corner i of the full clip rectangle, in the
 * order of a triangle strip that is clockwise on the screen. */
static void corner(int i, float *x, float *y) {
  *x = (i & 1) ? 1.0f : -1.0f;
  *y = (i & 2) ? -1.0f : 1.0f;
}

/* Draws the full clip rectangle at z 0.5 with the color c (no normal). */
static HRESULT quad7(LPDIRECT3DDEVICE7 dev, DWORD c) {
  pc_vertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    corner(i, &v[i].x, &v[i].y);
    v[i].z = 0.5f;
    v[i].c = c;
  }
  return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DFVF_XYZ | D3DFVF_DIFFUSE, v, 4,
                                    0);
}

/* Draws the full clip rectangle with normals to the camera. With
 * color 0, the vertices have no color. */
static HRESULT quad7n(LPDIRECT3DDEVICE7 dev, DWORD c) {
  pnc_vertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    corner(i, &v[i].x, &v[i].y);
    v[i].z = 0.5f;
    v[i].nx = v[i].ny = 0.0f;
    v[i].nz = -1.0f;
    v[i].c = c;
  }
  if (c)
    return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP,
                                      D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE, v, 4, 0);
  {
    struct {
      float x, y, z, nx, ny, nz;
    } w[4];
    for (i = 0; i < 4; i++) {
      w[i].x = v[i].x;
      w[i].y = v[i].y;
      w[i].z = v[i].z;
      w[i].nx = w[i].ny = 0.0f;
      w[i].nz = -1.0f;
    }
    return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DFVF_XYZ | D3DFVF_NORMAL, w, 4,
                                      0);
  }
}

/* Draws the full clip rectangle with the texture coordinates (u, v) at
 * all the corners. */
static HRESULT quad7t(LPDIRECT3DDEVICE7 dev, float u, float t) {
  pct_vertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    corner(i, &v[i].x, &v[i].y);
    v[i].z = 0.5f;
    v[i].c = 0xFFFFFFFFUL;
    v[i].u = u;
    v[i].v = t;
  }
  return dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP,
                                    D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, v, 4, 0);
}

/* Clears the full viewport of dev to the color c. */
static void clear7(LPDIRECT3DDEVICE7 dev, DWORD c) {
  CHECK(dev->lpVtbl->Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, c, 1.0f, 0) ==
        D3D_OK);
}

/* Sets m to the identity. */
static void ident(D3DMATRIX *m) {
  memset(m, 0, sizeof(*m));
  m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

/* Tests IDirect3D7, IDirect3DDevice7 (lights, material, viewport, clip
 * planes, vertex blending, texture transforms, state blocks) and
 * IDirect3DVertexBuffer7. */
static void test_dx7(LPDIRECTDRAW dd) {
  LPDIRECTDRAW7 dd7 = NULL;
  LPDIRECT3D7 d3d = NULL, d3d_got = NULL;
  LPDIRECT3DDEVICE7 dev = NULL;
  LPDIRECTDRAWSURFACE rt, z, ts, ts2;
  LPDIRECTDRAWSURFACE7 rt7 = NULL, ts7 = NULL, ts27 = NULL, got7 = NULL;
  LPDIRECT3DVERTEXBUFFER7 vb = NULL, tvb = NULL;
  D3DDEVICEDESC7 desc;
  D3DVIEWPORT7 v;
  D3DMATERIAL7 m;
  D3DLIGHT7 l, lg;
  D3DMATRIX mx;
  D3DVERTEXBUFFERDESC vbd;
  D3DDRAWPRIMITIVESTRIDEDDATA sd;
  D3DVALUE plane[4] = {1.0f, 0.0f, 0.0f, 0.0f}, pg[4];
  DWORD val, h, h2, h3, info[4];
  BOOL on;
  pbc_vertex bv[4];
  pc_vertex *pv;
  WORD idx[6] = {0, 1, 2, 1, 3, 2};
  void *p;
  int i;

  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirectDraw7, (void **)&dd7) == DD_OK);
  if (!dd7)
    return;
  CHECK(dd7->lpVtbl->QueryInterface(dd7, &IID_IDirect3D7, (void **)&d3d) == DD_OK);
  if (!d3d) {
    dd7->lpVtbl->Release(dd7);
    return;
  }
  dev7_count = 0;
  CHECK(d3d->lpVtbl->EnumDevices(d3d, count_devices7, NULL) == D3D_OK);
  CHECK(dev7_count == 3);

  rt = surface(dd, RT, RT, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE, NULL);
  z = surface(dd, RT, RT, DDSCAPS_ZBUFFER, NULL);
  CHECK(rt->lpVtbl->AddAttachedSurface(rt, z) == DD_OK);
  CHECK(rt->lpVtbl->QueryInterface(rt, &IID_IDirectDrawSurface7, (void **)&rt7) == DD_OK);
  CHECK(d3d->lpVtbl->CreateDevice(d3d, &IID_IDirect3DTnLHalDevice, rt7, &dev) == D3D_OK);
  if (!dev)
    goto done;
  CHECK(dev->lpVtbl->GetCaps(dev, &desc) == D3D_OK);
  CHECK(same_guid(&desc.deviceGUID, &IID_IDirect3DTnLHalDevice));
  CHECK(dev->lpVtbl->GetDirect3D(dev, &d3d_got) == D3D_OK && d3d_got == d3d);
  if (d3d_got)
    d3d_got->lpVtbl->Release(d3d_got);
  CHECK(dev->lpVtbl->GetRenderTarget(dev, &got7) == D3D_OK && got7 == rt7);
  if (got7)
    got7->lpVtbl->Release(got7);
  CHECK(dev->lpVtbl->GetInfo(dev, D3DDEVINFOID_TEXTUREMANAGER, info, sizeof(info)) == S_FALSE);

  /* The default states and the default viewport. */
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_LIGHTING, &val) == D3D_OK && val);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_SPECULARENABLE, &val) == D3D_OK &&
        !val);
  CHECK(dev->lpVtbl->GetViewport(dev, &v) == D3D_OK);
  CHECK(v.dwX == 0 && v.dwWidth == RT && v.dwHeight == RT && v.dvMaxZ == 1.0f);

  CHECK(dev->lpVtbl->BeginScene(dev) == D3D_OK);
  /* Clear, and unlit vertices without a viewport object. */
  clear7(dev, 0xFF0000FFUL);
  CHECK(pixel(rt, 5, 5) == 0x001F);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, FALSE);
  CHECK(quad7(dev, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800 && pixel(rt, 60, 60) == 0xF800);

  /* Lights and the material of the device. */
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, TRUE);
  memset(&m, 0, sizeof(m));
  m.diffuse.g = 1.0f;
  m.diffuse.a = 1.0f;
  CHECK(dev->lpVtbl->SetMaterial(dev, &m) == D3D_OK);
  memset(&l, 0, sizeof(l));
  l.dltType = D3DLIGHT_DIRECTIONAL;
  l.dcvDiffuse.r = l.dcvDiffuse.g = l.dcvDiffuse.b = 1.0f;
  l.dvDirection.z = 1.0f;
  CHECK(dev->lpVtbl->SetLight(dev, 0, &l) == D3D_OK);
  CHECK(dev->lpVtbl->GetLight(dev, 0, &lg) == D3D_OK && lg.dltType == D3DLIGHT_DIRECTIONAL);
  CHECK(dev->lpVtbl->GetLight(dev, 5, &lg) == DDERR_INVALIDPARAMS);
  CHECK(dev->lpVtbl->GetLightEnable(dev, 0, &on) == D3D_OK && !on);
  l.dltType = D3DLIGHT_PARALLELPOINT;
  CHECK(dev->lpVtbl->SetLight(dev, 1, &l) == DDERR_INVALIDPARAMS);
  clear7(dev, 0);
  CHECK(quad7n(dev, 0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x0000); /* the light is off */
  CHECK(dev->lpVtbl->LightEnable(dev, 0, TRUE) == D3D_OK);
  CHECK(dev->lpVtbl->GetLightEnable(dev, 0, &on) == D3D_OK && on);
  CHECK(quad7n(dev, 0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x07E0);
  /* The color of the vertices replaces the diffuse color of the
   * material (D3DRENDERSTATE_COLORVERTEX). */
  CHECK(quad7n(dev, 0xFF0000FFUL) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x001F);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_COLORVERTEX, FALSE);
  CHECK(quad7n(dev, 0xFF0000FFUL) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x07E0);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_COLORVERTEX, TRUE);
  /* LightEnable makes a light that does not exist: a white directional
   * light along z. */
  CHECK(dev->lpVtbl->LightEnable(dev, 0, FALSE) == D3D_OK);
  CHECK(dev->lpVtbl->LightEnable(dev, 7, TRUE) == D3D_OK);
  clear7(dev, 0);
  CHECK(quad7n(dev, 0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x07E0);
  CHECK(dev->lpVtbl->LightEnable(dev, 7, FALSE) == D3D_OK);
  /* The ambient light and the ambient color of the material. A vertex
   * without a normal is lit too. */
  m.ambient.r = 1.0f;
  dev->lpVtbl->SetMaterial(dev, &m);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_AMBIENT, 0xFFFFFFFFUL);
  CHECK(quad7(dev, 0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_AMBIENT, 0);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, FALSE);

  /* The viewport. */
  clear7(dev, 0);
  v.dwX = 0;
  v.dwY = 0;
  v.dwWidth = RT / 2;
  v.dwHeight = RT;
  v.dvMinZ = 0.0f;
  v.dvMaxZ = 1.0f;
  CHECK(dev->lpVtbl->SetViewport(dev, &v) == D3D_OK);
  clear7(dev, 0xFF0000FFUL);
  v.dwWidth = RT;
  CHECK(dev->lpVtbl->SetViewport(dev, &v) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x001F && pixel(rt, 60, 5) == 0x0000);
  v.dwWidth = RT / 2;
  dev->lpVtbl->SetViewport(dev, &v);
  CHECK(quad7(dev, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800 && pixel(rt, 60, 5) == 0x0000);
  v.dwWidth = RT + 1;
  CHECK(dev->lpVtbl->SetViewport(dev, &v) == DDERR_INVALIDPARAMS);
  v.dwWidth = RT;
  dev->lpVtbl->SetViewport(dev, &v);

  /* A user clip plane: x >= 0 in world space. */
  CHECK(dev->lpVtbl->SetClipPlane(dev, 0, plane) == D3D_OK);
  CHECK(dev->lpVtbl->GetClipPlane(dev, 0, pg) == D3D_OK && pg[0] == 1.0f);
  CHECK(dev->lpVtbl->SetClipPlane(dev, 6, plane) == DDERR_INVALIDPARAMS);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CLIPPLANEENABLE, D3DCLIPPLANE0);
  clear7(dev, 0);
  CHECK(quad7(dev, 0xFFFF0000UL) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x0000 && pixel(rt, 60, 5) == 0xF800);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CLIPPLANEENABLE, 0);

  /* Vertex blending: weight 1 uses the world matrix, weight 0 uses
   * WORLD1, which moves the vertices out of the view. */
  ident(&mx);
  mx._41 = 10.0f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_WORLD1, &mx) == D3D_OK);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_VERTEXBLEND, D3DVBLEND_1WEIGHT);
  for (i = 0; i < 4; i++) {
    corner(i, &bv[i].x, &bv[i].y);
    bv[i].z = 0.5f;
    bv[i].b = 1.0f;
    bv[i].c = 0xFF00FF00UL;
  }
  clear7(dev, 0);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DFVF_XYZB1 | D3DFVF_DIFFUSE, bv, 4,
                                   0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x07E0);
  for (i = 0; i < 4; i++)
    bv[i].b = 0.0f;
  clear7(dev, 0);
  CHECK(dev->lpVtbl->DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, D3DFVF_XYZB1 | D3DFVF_DIFFUSE, bv, 4,
                                   0) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x0000);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_VERTEXBLEND, D3DVBLEND_DISABLE);

  /* Textures are surfaces. The texture has a red and a blue texel. */
  ts = surface(dd, 2, 1, DDSCAPS_TEXTURE, NULL);
  set_pixel(ts, 0, 0, 0xF800);
  set_pixel(ts, 1, 0, 0x001F);
  CHECK(ts->lpVtbl->QueryInterface(ts, &IID_IDirectDrawSurface7, (void **)&ts7) == DD_OK);
  CHECK(dev->lpVtbl->SetTexture(dev, 0, ts7) == D3D_OK);
  CHECK(dev->lpVtbl->GetTexture(dev, 0, &got7) == D3D_OK && got7 == ts7);
  if (got7)
    got7->lpVtbl->Release(got7);
  CHECK(quad7t(dev, 0.25f, 0.5f) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800);
  /* A texture transform of 2D coordinates: the third row moves u. */
  ident(&mx);
  mx._31 = 0.5f;
  CHECK(dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_TEXTURE0, &mx) == D3D_OK);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
  CHECK(quad7t(dev, 0.25f, 0.5f) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0x001F);
  /* Coordinates from the camera-space position: u = x / 2 + 0.5. */
  ident(&mx);
  mx._11 = 0.5f;
  mx._41 = 0.5f;
  dev->lpVtbl->SetTransform(dev, D3DTRANSFORMSTATE_TEXTURE0, &mx);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_TEXCOORDINDEX,
                                    D3DTSS_TCI_CAMERASPACEPOSITION);
  CHECK(quad7t(dev, 0.0f, 0.0f) == D3D_OK);
  CHECK(pixel(rt, 5, 5) == 0xF800 && pixel(rt, 60, 5) == 0x001F);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_TEXCOORDINDEX, 0);
  dev->lpVtbl->SetTextureStageState(dev, 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
  /* Load copies the pixels of a texture. */
  ts2 = surface(dd, 2, 1, DDSCAPS_TEXTURE, NULL);
  CHECK(ts2->lpVtbl->QueryInterface(ts2, &IID_IDirectDrawSurface7, (void **)&ts27) == DD_OK);
  CHECK(dev->lpVtbl->Load(dev, ts27, NULL, ts7, NULL, 0) == D3D_OK);
  CHECK(pixel(ts2, 0, 0) == 0xF800 && pixel(ts2, 1, 0) == 0x001F);
  CHECK(dev->lpVtbl->SetTexture(dev, 0, NULL) == D3D_OK);

  /* State blocks. */
  CHECK(dev->lpVtbl->CreateStateBlock(dev, D3DSBT_ALL, &h) == D3D_OK);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, TRUE);
  CHECK(dev->lpVtbl->ApplyStateBlock(dev, h) == D3D_OK);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_LIGHTING, &val) == D3D_OK && !val);
  CHECK(dev->lpVtbl->EndStateBlock(dev, &h2) == D3DERR_NOTINBEGINSTATEBLOCK);
  CHECK(dev->lpVtbl->BeginStateBlock(dev) == D3D_OK);
  CHECK(dev->lpVtbl->BeginStateBlock(dev) == D3DERR_INBEGINSTATEBLOCK);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
  CHECK(dev->lpVtbl->ApplyStateBlock(dev, h) == D3DERR_INBEGINSTATEBLOCK);
  CHECK(dev->lpVtbl->EndStateBlock(dev, &h2) == D3D_OK);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_CULLMODE, &val) == D3D_OK &&
        val == D3DCULL_CCW); /* recorded, not set */
  CHECK(dev->lpVtbl->ApplyStateBlock(dev, h2) == D3D_OK);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_CULLMODE, &val) == D3D_OK &&
        val == D3DCULL_NONE);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CULLMODE, D3DCULL_CW);
  CHECK(dev->lpVtbl->CaptureStateBlock(dev, h2) == D3D_OK);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_CULLMODE, D3DCULL_CCW);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, TRUE);
  dev->lpVtbl->ApplyStateBlock(dev, h2);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_CULLMODE, &val) == D3D_OK &&
        val == D3DCULL_CW);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_LIGHTING, &val) == D3D_OK && val);
  CHECK(dev->lpVtbl->DeleteStateBlock(dev, h2) == D3D_OK);
  CHECK(dev->lpVtbl->ApplyStateBlock(dev, h2) == D3DERR_INVALIDSTATEBLOCK);
  /* A pixel block keeps ZENABLE, but not LIGHTING. A vertex block
   * keeps the lights. */
  CHECK(dev->lpVtbl->CreateStateBlock(dev, D3DSBT_PIXELSTATE, &h2) == D3D_OK);
  dev->lpVtbl->LightEnable(dev, 0, TRUE);
  CHECK(dev->lpVtbl->CreateStateBlock(dev, D3DSBT_VERTEXSTATE, &h3) == D3D_OK);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_ZENABLE, FALSE);
  dev->lpVtbl->SetRenderState(dev, D3DRENDERSTATE_LIGHTING, FALSE);
  dev->lpVtbl->LightEnable(dev, 0, FALSE);
  dev->lpVtbl->ApplyStateBlock(dev, h2);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_ZENABLE, &val) == D3D_OK && val);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_LIGHTING, &val) == D3D_OK && !val);
  dev->lpVtbl->ApplyStateBlock(dev, h3);
  CHECK(dev->lpVtbl->GetLightEnable(dev, 0, &on) == D3D_OK && on);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_LIGHTING, &val) == D3D_OK && val);
  dev->lpVtbl->ApplyStateBlock(dev, h); /* all the states of the start */
  CHECK(dev->lpVtbl->GetLightEnable(dev, 0, &on) == D3D_OK && !on);
  CHECK(dev->lpVtbl->GetRenderState(dev, D3DRENDERSTATE_CULLMODE, &val) == D3D_OK &&
        val == D3DCULL_CCW);

  /* IDirect3DVertexBuffer7. */
  memset(&vbd, 0, sizeof(vbd));
  vbd.dwSize = sizeof(vbd);
  vbd.dwFVF = D3DFVF_XYZ | D3DFVF_DIFFUSE;
  vbd.dwNumVertices = 8;
  CHECK(d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &vb, 0) == D3D_OK);
  if (vb) {
    CHECK(vb->lpVtbl->Lock(vb, DDLOCK_WAIT, &p, NULL) == D3D_OK);
    pv = (pc_vertex *)p;
    for (i = 0; i < 8; i++) {
      corner(i & 3, &pv[i].x, &pv[i].y);
      pv[i].z = 0.5f;
      pv[i].c = i < 4 ? 0xFFFF0000UL : 0xFF00FF00UL;
    }
    pv[0].x = pv[0].y = 0.0f; /* for ProcessVertices */
    CHECK(vb->lpVtbl->Unlock(vb) == D3D_OK);
    clear7(dev, 0);
    CHECK(dev->lpVtbl->DrawPrimitiveVB(dev, D3DPT_TRIANGLESTRIP, vb, 4, 4, 0) == D3D_OK);
    CHECK(pixel(rt, 5, 5) == 0x07E0);
    CHECK(dev->lpVtbl->DrawPrimitiveVB(dev, D3DPT_TRIANGLESTRIP, vb, 6, 4, 0) ==
          DDERR_INVALIDPARAMS);
    clear7(dev, 0);
    CHECK(dev->lpVtbl->DrawIndexedPrimitiveVB(dev, D3DPT_TRIANGLELIST, vb, 4, 4, idx, 6, 0) ==
          D3D_OK);
    CHECK(pixel(rt, 5, 5) == 0x07E0 && pixel(rt, 60, 60) == 0x07E0);
    vbd.dwFVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
    CHECK(d3d->lpVtbl->CreateVertexBuffer(d3d, &vbd, &tvb, 0) == D3D_OK);
  }
  if (tvb) {
    tc_vertex *o;
    CHECK(tvb->lpVtbl->ProcessVertices(tvb, D3DVOP_TRANSFORM, 0, 4, vb, 0, dev, 0) == D3D_OK);
    CHECK(tvb->lpVtbl->Lock(tvb, DDLOCK_WAIT, &p, NULL) == D3D_OK);
    o = (tc_vertex *)p;
    CHECK(o[0].x == RT / 2 && o[0].y == RT / 2 && o[0].z == 0.5f && o[0].c == 0xFFFF0000UL);
    tvb->lpVtbl->Unlock(tvb);
    memset(&sd, 0, sizeof(sd));
    sd.position.lpvData = &bv[0].x;
    sd.position.dwStride = sizeof(bv[0]);
    sd.diffuse.lpvData = &bv[0].c;
    sd.diffuse.dwStride = sizeof(bv[0]);
    bv[0].x = 1.0f;
    bv[0].y = -1.0f;
    CHECK(tvb->lpVtbl->ProcessVerticesStrided(tvb, D3DVOP_TRANSFORM, 1, 1, &sd,
                                              D3DFVF_XYZ | D3DFVF_DIFFUSE, dev, 0) == D3D_OK);
    CHECK(tvb->lpVtbl->Lock(tvb, DDLOCK_WAIT, &p, NULL) == D3D_OK);
    o = (tc_vertex *)p;
    CHECK(o[1].x == RT && o[1].y == RT && o[1].c == 0xFF00FF00UL);
    tvb->lpVtbl->Unlock(tvb);
    CHECK(tvb->lpVtbl->Release(tvb) == 0);
  }
  if (vb)
    CHECK(vb->lpVtbl->Release(vb) == 0);
  CHECK(dev->lpVtbl->EndScene(dev) == D3D_OK);

  CHECK(dev->lpVtbl->Release(dev) == 0);
  ts27->lpVtbl->Release(ts27);
  ts2->lpVtbl->Release(ts2);
  ts7->lpVtbl->Release(ts7);
  ts->lpVtbl->Release(ts);
done:
  if (rt7)
    rt7->lpVtbl->Release(rt7);
  z->lpVtbl->Release(z);
  rt->lpVtbl->Release(rt);
  d3d->lpVtbl->Release(d3d);
  dd7->lpVtbl->Release(dd7);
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
    test_execute(dd);
    test_dx6(dd);
    test_dx7(dd);
    CHECK(dd->lpVtbl->Release(dd) == 0);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("d3d");
}
