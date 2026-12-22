/* d3d8_test.c - tests of softgfx Direct3D 8 with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <d3d8.h>

#include "harness.h"

#define RT 64

/* A transformed vertex with a color. */
typedef struct tl_vertex {
  float x, y, z, rhw;
  DWORD color;
} tl_vertex;
#define TL_FVF (D3DFVF_XYZRHW | D3DFVF_DIFFUSE)

/* A transformed vertex with texture coordinates. */
typedef struct tex_vertex {
  float x, y, z, rhw;
  float u, v;
} tex_vertex;
#define TEX_FVF (D3DFVF_XYZRHW | D3DFVF_TEX1)

/* Gives the pixel (x, y) of a 32-bit surface without its alpha. */
static DWORD pixel(IDirect3DSurface8 *s, int x, int y) {
  D3DLOCKED_RECT lr;
  DWORD v;
  if (IDirect3DSurface8_LockRect(s, &lr, NULL, D3DLOCK_READONLY) != D3D_OK)
    return 0xDEAD;
  v = ((const DWORD *)(const void *)((const BYTE *)lr.pBits + (long)y * lr.Pitch))[x];
  IDirect3DSurface8_UnlockRect(s);
  return v & 0xFFFFFF;
}

/* Gives the pixel (x, y) of the back buffer. */
static DWORD back_pixel(IDirect3DDevice8 *dev, int x, int y) {
  IDirect3DSurface8 *bb = NULL;
  DWORD v;
  if (IDirect3DDevice8_GetBackBuffer(dev, 0, D3DBACKBUFFER_TYPE_MONO, &bb) != D3D_OK)
    return 0xDEAD;
  v = pixel(bb, x, y);
  IDirect3DSurface8_Release(bb);
  return v;
}

/* Fills a quad of transformed vertices that covers the rectangle. */
static void quad(tl_vertex *v, float x0, float y0, float x1, float y1, DWORD c) {
  int i;
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? x1 : x0;
    v[i].y = i & 2 ? y1 : y0;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].color = c;
  }
}

/* Tests the Direct3D 8 object. */
static void test_object(IDirect3D8 *d3d) {
  D3DADAPTER_IDENTIFIER8 id;
  D3DCAPS8 caps;
  D3DDISPLAYMODE m;
  CHECK(IDirect3D8_GetAdapterCount(d3d) == 1);
  CHECK(IDirect3D8_GetAdapterIdentifier(d3d, 0, 0, &id) == D3D_OK);
  CHECK(strcmp(id.Driver, "softgfx") == 0);
  CHECK(IDirect3D8_GetAdapterIdentifier(d3d, 1, 0, &id) == D3DERR_INVALIDCALL);
  CHECK(IDirect3D8_GetAdapterDisplayMode(d3d, 0, &m) == D3D_OK);
  CHECK(m.Width > 0 && m.Height > 0);
  CHECK(IDirect3D8_GetDeviceCaps(d3d, 0, D3DDEVTYPE_HAL, &caps) == D3D_OK);
  CHECK(caps.MaxTextureWidth == 1024);
  CHECK(caps.MaxStreams == 16);
  CHECK(caps.VertexShaderVersion == 0);
  CHECK(IDirect3D8_CheckDeviceType(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8,
                                   TRUE) == D3D_OK);
  CHECK(IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0,
                                     D3DRTYPE_TEXTURE, D3DFMT_DXT1) == D3D_OK);
  CHECK(IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                     D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE,
                                     D3DFMT_D24S8) == D3D_OK);
  CHECK(IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0,
                                     D3DRTYPE_TEXTURE, D3DFMT_UNKNOWN) == D3DERR_NOTAVAILABLE);
  CHECK(IDirect3D8_CheckDeviceMultiSampleType(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, TRUE,
                                              D3DMULTISAMPLE_2_SAMPLES) == D3DERR_NOTAVAILABLE);
  CHECK(IDirect3D8_CheckDepthStencilMatch(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                          D3DFMT_X8R8G8B8, D3DFMT_D16) == D3D_OK);
}

/* Makes a windowed device with a back buffer of RT x RT and a depth
 * buffer. */
static IDirect3DDevice8 *make_device(IDirect3D8 *d3d) {
  D3DPRESENT_PARAMETERS pp;
  IDirect3DDevice8 *dev = NULL;
  memset(&pp, 0, sizeof(pp));
  pp.BackBufferWidth = RT;
  pp.BackBufferHeight = RT;
  pp.BackBufferFormat = D3DFMT_X8R8G8B8;
  pp.BackBufferCount = 1;
  pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
  pp.Windowed = TRUE;
  pp.EnableAutoDepthStencil = TRUE;
  pp.AutoDepthStencilFormat = D3DFMT_D16;
  pp.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
  CHECK(IDirect3D8_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, NULL, 0, &pp, &dev) ==
        D3DERR_INVALIDCALL);
  CHECK(IDirect3D8_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, NULL,
                                D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev) == D3D_OK);
  return dev;
}

/* Tests clears and draws with an FVF code. */
static void test_draws(IDirect3DDevice8 *dev) {
  tl_vertex v[4];
  IDirect3DSurface8 *ds = NULL;
  CHECK(IDirect3DDevice8_GetDepthStencilSurface(dev, &ds) == D3D_OK);
  if (ds)
    IDirect3DSurface8_Release(ds);
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF0000, 1.0f,
                               0) == D3D_OK);
  CHECK(back_pixel(dev, 5, 5) == 0xFF0000);
  CHECK(IDirect3DDevice8_BeginScene(dev) == D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_LIGHTING, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  quad(v, 0, 0, RT / 2, RT / 2, 0x00FF00);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_EndScene(dev) == D3D_OK);
  CHECK(back_pixel(dev, 5, 5) == 0x00FF00);
  CHECK(back_pixel(dev, 50, 50) == 0xFF0000);
  CHECK(IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL) == D3D_OK);
}

/* Tests vertex buffers, index buffers and the base vertex index. */
static void test_buffers(IDirect3DDevice8 *dev) {
  IDirect3DVertexBuffer8 *vb = NULL, *got = NULL;
  IDirect3DIndexBuffer8 *ib = NULL;
  D3DVERTEXBUFFER_DESC vd;
  BYTE *p;
  UINT stride = 0, base = 0;
  CHECK(IDirect3DDevice8_CreateVertexBuffer(dev, 8 * sizeof(tl_vertex), D3DUSAGE_WRITEONLY,
                                            TL_FVF, D3DPOOL_MANAGED, &vb) == D3D_OK);
  CHECK(IDirect3DDevice8_CreateIndexBuffer(dev, 6 * sizeof(WORD), D3DUSAGE_WRITEONLY,
                                           D3DFMT_INDEX16, D3DPOOL_MANAGED, &ib) == D3D_OK);
  if (!vb || !ib)
    return;
  CHECK(IDirect3DVertexBuffer8_GetDesc(vb, &vd) == D3D_OK);
  CHECK(vd.FVF == TL_FVF && vd.Size == 8 * sizeof(tl_vertex));
  CHECK(IDirect3DVertexBuffer8_Lock(vb, 0, 0, &p, 0) == D3D_OK);
  /* Vertices 0-3 are a quad that is not drawn; 4-7 cover the right
   * half. */
  quad((tl_vertex *)(void *)p, 0, 0, 1, 1, 0xFFFFFF);
  quad((tl_vertex *)(void *)p + 4, RT / 2, 0, RT, RT, 0x0000FF);
  IDirect3DVertexBuffer8_Unlock(vb);
  CHECK(IDirect3DIndexBuffer8_Lock(ib, 0, 0, &p, 0) == D3D_OK);
  {
    static const WORD idx[6] = {0, 1, 2, 2, 1, 3};
    memcpy(p, idx, sizeof(idx));
  }
  IDirect3DIndexBuffer8_Unlock(ib);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 0, vb, sizeof(tl_vertex)) == D3D_OK);
  CHECK(IDirect3DDevice8_SetIndices(dev, ib, 4) == D3D_OK);
  CHECK(IDirect3DDevice8_GetStreamSource(dev, 0, &got, &stride) == D3D_OK);
  CHECK(got == vb && stride == sizeof(tl_vertex));
  if (got)
    IDirect3DVertexBuffer8_Release(got);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_BeginScene(dev) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 4, 0, 2) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 4, 4, 2) ==
        D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_EndScene(dev) == D3D_OK);
  CHECK(back_pixel(dev, 50, 10) == 0x0000FF);
  CHECK(back_pixel(dev, 0, 0) == 0);
  /* DrawPrimitive from vertex 4. */
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 4, 2) == D3D_OK);
  CHECK(back_pixel(dev, 50, 10) == 0x0000FF);
  CHECK(IDirect3DDevice8_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 5, 2) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_GetIndices(dev, &ib, &base) == D3D_OK);
  CHECK(base == 4);
  IDirect3DIndexBuffer8_Release(ib); /* the reference of GetIndices */
  /* A draw with the data of the program removes stream 0. */
  {
    tl_vertex v[4];
    quad(v, 0, 0, 2, 2, 0x123456);
    CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
          D3D_OK);
  }
  CHECK(IDirect3DDevice8_GetStreamSource(dev, 0, &got, &stride) == D3D_OK);
  CHECK(got == NULL);
  IDirect3DVertexBuffer8_Release(vb);
  IDirect3DIndexBuffer8_Release(ib);
}

/* Tests a vertex shader declaration with two streams. */
static void test_declaration(IDirect3DDevice8 *dev) {
  static const DWORD decl[] = {D3DVSD_STREAM(0), D3DVSD_REG(D3DVSDE_POSITION, D3DVSDT_FLOAT4),
                               D3DVSD_STREAM(1), D3DVSD_SKIP(1),
                               D3DVSD_REG(D3DVSDE_DIFFUSE, D3DVSDT_D3DCOLOR), D3DVSD_END()};
  float pos[4][4];
  DWORD col[4][2];
  IDirect3DVertexBuffer8 *b0 = NULL, *b1 = NULL;
  DWORD h = 0, size = 0;
  BYTE *p;
  int i;
  for (i = 0; i < 4; i++) {
    pos[i][0] = i & 1 ? (float)RT : 0.0f;
    pos[i][1] = i & 2 ? (float)RT : RT / 2.0f;
    pos[i][2] = 0.5f;
    pos[i][3] = 1.0f;
    col[i][0] = 0xDEADBEEF; /* skipped */
    col[i][1] = 0xFFFF00;
  }
  CHECK(IDirect3DDevice8_CreateVertexShader(dev, decl, NULL, &h, 0) == D3D_OK);
  CHECK(h & 1);
  CHECK(IDirect3DDevice8_GetVertexShaderDeclaration(dev, h, NULL, &size) == D3D_OK);
  CHECK(size == sizeof(decl));
  CHECK(IDirect3DDevice8_CreateVertexBuffer(dev, sizeof(pos), 0, 0, D3DPOOL_SYSTEMMEM, &b0) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_CreateVertexBuffer(dev, sizeof(col), 0, 0, D3DPOOL_SYSTEMMEM, &b1) ==
        D3D_OK);
  if (!b0 || !b1)
    return;
  IDirect3DVertexBuffer8_Lock(b0, 0, 0, &p, 0);
  memcpy(p, pos, sizeof(pos));
  IDirect3DVertexBuffer8_Unlock(b0);
  IDirect3DVertexBuffer8_Lock(b1, 0, 0, &p, 0);
  memcpy(p, col, sizeof(col));
  IDirect3DVertexBuffer8_Unlock(b1);
  /* The draw reads the two streams; stream 1 is not set in the second
   * draw. */
  CHECK(IDirect3DDevice8_SetVertexShader(dev, h) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 0, b0, sizeof(pos[0])) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 1, b1, sizeof(col[0])) == D3D_OK);
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 0, 2) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 1, NULL, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 0, 2) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 0, NULL, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_DeleteVertexShader(dev, h) == D3D_OK);
  CHECK(IDirect3DDevice8_DeleteVertexShader(dev, h) == D3DERR_INVALIDCALL);
  IDirect3DVertexBuffer8_Release(b0);
  IDirect3DVertexBuffer8_Release(b1);
}

/* Tests textures, levels and texture draws. */
static void test_textures(IDirect3DDevice8 *dev) {
  IDirect3DTexture8 *t = NULL;
  IDirect3DSurface8 *lvl = NULL;
  IDirect3DBaseTexture8 *got = NULL;
  D3DSURFACE_DESC d;
  D3DLOCKED_RECT lr;
  tex_vertex v[4];
  int i, x, y;
  CHECK(IDirect3DDevice8_CreateTexture(dev, 8, 8, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t) ==
        D3D_OK);
  if (!t)
    return;
  CHECK(IDirect3DTexture8_GetLevelCount(t) == 4);
  CHECK(IDirect3DTexture8_GetLevelDesc(t, 1, &d) == D3D_OK);
  CHECK(d.Width == 4 && d.Height == 4 && d.Format == D3DFMT_A8R8G8B8);
  CHECK(IDirect3DTexture8_GetType(t) == D3DRTYPE_TEXTURE);
  CHECK(IDirect3DTexture8_GetSurfaceLevel(t, 0, &lvl) == D3D_OK);
  if (lvl) {
    IDirect3DTexture8 *c = NULL;
    CHECK(IDirect3DSurface8_GetContainer(lvl, &IID_IDirect3DTexture8, (void **)&c) == D3D_OK);
    CHECK(c == t);
    if (c)
      IDirect3DTexture8_Release(c);
    IDirect3DSurface8_Release(lvl);
  }
  CHECK(IDirect3DTexture8_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (y = 0; y < 8; y++)
    for (x = 0; x < 8; x++)
      ((DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = 0xFF0080FF;
  CHECK(IDirect3DTexture8_UnlockRect(t, 0) == D3D_OK);
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? (float)RT : 0.0f;
    v[i].y = i & 2 ? (float)RT : 0.0f;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].u = i & 1 ? 1.0f : 0.0f;
    v[i].v = i & 2 ? 1.0f : 0.0f;
  }
  CHECK(IDirect3DDevice8_SetTexture(dev, 0, (IDirect3DBaseTexture8 *)t) == D3D_OK);
  CHECK(IDirect3DDevice8_GetTexture(dev, 0, &got) == D3D_OK);
  CHECK(got == (IDirect3DBaseTexture8 *)t);
  /* The vtable of the texture has the functions of IDirect3DTexture8.
   * A call through the base interface is correct COM, but the function
   * sanitizer of clang reports it, so the test uses the texture type. */
  if (got)
    IDirect3DTexture8_Release((IDirect3DTexture8 *)got);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_MIPFILTER, D3DTEXF_POINT) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TEX_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0x0080FF);
  CHECK(IDirect3DDevice8_SetTexture(dev, 0, NULL) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) ==
        D3D_OK);
  IDirect3DTexture8_Release(t);
}

/* Gives 1 when each channel of the colors a and b differs by at most 2. */
static int near_color(DWORD a, DWORD b) {
  int i;
  for (i = 0; i < 24; i += 8) {
    int d = (int)((a >> i) & 255) - (int)((b >> i) & 255);
    if (d < -2 || d > 2)
      return 0;
  }
  return 1;
}

/* Tests D3DTOP_MULTIPLYADD: arg1 + arg2 * arg0. */
static void test_multiply_add(IDirect3DDevice8 *dev) {
  tl_vertex v[4];
  DWORD passes = 0;
  quad(v, 0, 0, RT, RT, 0x808080);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_TEXTUREFACTOR, 0x00300000) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MULTIPLYADD) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG0, D3DTA_DIFFUSE) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TFACTOR) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE) == D3D_OK);
  CHECK(IDirect3DDevice8_ValidateDevice(dev, &passes) == D3D_OK && passes == 1);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  /* 0x30 + 0x80 * 0x80 / 255 = 0x70 for red, 0x40 for green and blue. */
  CHECK(near_color(back_pixel(dev, 10, 10), 0x704040));
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG0, D3DTA_CURRENT) == D3D_OK);
}

/* Tests a render target texture and CopyRects. */
static void test_targets(IDirect3DDevice8 *dev) {
  IDirect3DTexture8 *t = NULL;
  IDirect3DSurface8 *lvl = NULL, *old = NULL, *img = NULL, *ds = NULL;
  tl_vertex v[4];
  CHECK(IDirect3DDevice8_CreateTexture(dev, 32, 32, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8,
                                       D3DPOOL_MANAGED, &t) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_CreateTexture(dev, 32, 32, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8,
                                       D3DPOOL_DEFAULT, &t) == D3D_OK);
  if (!t)
    return;
  IDirect3DTexture8_GetSurfaceLevel(t, 0, &lvl);
  IDirect3DDevice8_GetRenderTarget(dev, &old);
  IDirect3DDevice8_GetDepthStencilSurface(dev, &ds);
  /* A near quad in the depth stencil surface of the back buffer. */
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE) == D3D_OK);
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  quad(v, 0, 0, RT, RT, 0x00FF00);
  v[0].z = v[1].z = v[2].z = v[3].z = 0.2f;
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderTarget(dev, lvl, NULL) == D3D_OK);
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0x404040, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  quad(v, 0, 0, 16, 16, 0xFF00FF);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  /* CopyRects reads what the device drew. */
  CHECK(IDirect3DDevice8_CreateImageSurface(dev, 32, 32, D3DFMT_X8R8G8B8, &img) == D3D_OK);
  if (img) {
    CHECK(IDirect3DDevice8_CopyRects(dev, lvl, NULL, 0, img, NULL) == D3D_OK);
    CHECK(pixel(img, 4, 4) == 0xFF00FF);
    CHECK(pixel(img, 20, 20) == 0x404040);
    IDirect3DSurface8_Release(img);
  }
  CHECK(IDirect3DDevice8_SetRenderTarget(dev, old, ds) == D3D_OK);
  /* The depth stencil surface kept its values: a far quad is hidden. */
  quad(v, 0, 0, RT, RT, 0x0000FF);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
        D3D_OK);
  CHECK(back_pixel(dev, 40, 40) == 0x00FF00);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_FALSE) == D3D_OK);
  if (old)
    IDirect3DSurface8_Release(old);
  if (ds)
    IDirect3DSurface8_Release(ds);
  IDirect3DSurface8_Release(lvl);
  IDirect3DTexture8_Release(t);
}

/* Tests the state blocks with the states of Direct3D 8. */
static void test_state_blocks(IDirect3DDevice8 *dev) {
  IDirect3DVertexBuffer8 *vb = NULL, *got = NULL;
  DWORD token = 0, v = 0, h = 0, all = 0;
  UINT stride = 0;
  float c[4] = {1, 2, 3, 4}, r[4];
  CHECK(IDirect3DDevice8_CreateVertexBuffer(dev, 64, 0, 0, D3DPOOL_SYSTEMMEM, &vb) == D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGENABLE, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice8_BeginStateBlock(dev) == D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGENABLE, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 2, vb, 16) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShaderConstant(dev, 5, c, 1) == D3D_OK);
  CHECK(IDirect3DDevice8_EndStateBlock(dev, &token) == D3D_OK);
  /* Recording does not change the device. */
  CHECK(IDirect3DDevice8_GetRenderState(dev, D3DRS_FOGENABLE, &v) == D3D_OK);
  CHECK(v == FALSE);
  CHECK(IDirect3DDevice8_GetStreamSource(dev, 2, &got, &stride) == D3D_OK);
  CHECK(got == NULL);
  CHECK(IDirect3DDevice8_ApplyStateBlock(dev, token) == D3D_OK);
  CHECK(IDirect3DDevice8_GetRenderState(dev, D3DRS_FOGENABLE, &v) == D3D_OK);
  CHECK(v == TRUE);
  CHECK(IDirect3DDevice8_GetStreamSource(dev, 2, &got, &stride) == D3D_OK);
  CHECK(got == vb && stride == 16);
  if (got)
    IDirect3DVertexBuffer8_Release(got);
  CHECK(IDirect3DDevice8_GetVertexShaderConstant(dev, 5, r, 1) == D3D_OK);
  CHECK(r[2] == 3.0f);
  CHECK(IDirect3DDevice8_DeleteStateBlock(dev, token) == D3D_OK);
  /* A block of all the states keeps the vertex shader. */
  CHECK(IDirect3DDevice8_GetVertexShader(dev, &h) == D3D_OK);
  CHECK(IDirect3DDevice8_CreateStateBlock(dev, D3DSBT_ALL, &all) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TEX_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 2, NULL, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_ApplyStateBlock(dev, all) == D3D_OK);
  CHECK(IDirect3DDevice8_GetVertexShader(dev, &v) == D3D_OK);
  CHECK(v == h);
  CHECK(IDirect3DDevice8_GetStreamSource(dev, 2, &got, &stride) == D3D_OK);
  CHECK(got == vb);
  if (got)
    IDirect3DVertexBuffer8_Release(got);
  CHECK(IDirect3DDevice8_DeleteStateBlock(dev, all) == D3D_OK);
  CHECK(IDirect3DDevice8_SetStreamSource(dev, 2, NULL, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGENABLE, FALSE) == D3D_OK);
  IDirect3DVertexBuffer8_Release(vb);
}

/* Tests the methods that are not available yet and private data. */
static void test_misc(IDirect3DDevice8 *dev) {
  static const DWORD ps[] = {0xFFFF0101, 0x0000FFFF};
  static const GUID tag = {0x12345678, 1, 2, {3, 4, 5, 6, 7, 8, 9, 10}};
  IDirect3DSurface8 *s = NULL;
  IDirect3D8 *d3d = NULL;
  DWORD h = 1, val = 42, got = 0, size = sizeof(got);
  CHECK(IDirect3DDevice8_CreatePixelShader(dev, ps, &h) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_SetPixelShader(dev, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_GetDirect3D(dev, &d3d) == D3D_OK);
  if (d3d)
    IDirect3D8_Release(d3d);
  CHECK(IDirect3DDevice8_CreateImageSurface(dev, 4, 4, D3DFMT_R5G6B5, &s) == D3D_OK);
  if (s) {
    CHECK(IDirect3DSurface8_SetPrivateData(s, &tag, &val, sizeof(val), 0) == D3D_OK);
    CHECK(IDirect3DSurface8_GetPrivateData(s, &tag, &got, &size) == D3D_OK);
    CHECK(got == 42);
    CHECK(IDirect3DSurface8_FreePrivateData(s, &tag) == D3D_OK);
    CHECK(IDirect3DSurface8_GetPrivateData(s, &tag, &got, &size) == D3DERR_NOTFOUND);
    IDirect3DSurface8_Release(s);
  }
}

int main(void) {
  IDirect3D8 *d3d;
  IDirect3DDevice8 *dev;
  CHECK(Direct3DCreate8(D3D_SDK_VERSION + 1) == NULL);
  d3d = Direct3DCreate8(D3D_SDK_VERSION);
  CHECK(d3d != NULL);
  if (!d3d)
    return DONE("d3d8");
  test_object(d3d);
  dev = make_device(d3d);
  if (dev) {
    test_draws(dev);
    test_buffers(dev);
    test_declaration(dev);
    test_textures(dev);
    test_multiply_add(dev);
    test_targets(dev);
    test_state_blocks(dev);
    test_misc(dev);
    CHECK(IDirect3DDevice8_Release(dev) == 0);
  }
  CHECK(IDirect3D8_Release(d3d) == 0);
  return DONE("d3d8");
}
