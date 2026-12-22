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
  CHECK(caps.VertexShaderVersion == D3DVS_VERSION(1, 1));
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

/* The tokens of the shaders. */
#define T_DST(type, n, mask) (0x80000000UL | ((DWORD)(type) << 28) | ((DWORD)(mask) << 16) | (n))
#define T_SRC(type, n) (0x80000000UL | ((DWORD)(type) << 28) | D3DSP_NOSWIZZLE | (n))
#define T_ALL 15

/* Draws the quad v (4 vertices of stride bytes) as a strip after a
 * clear to black. */
static void draw_quad(IDirect3DDevice8 *dev, const void *v, UINT stride) {
  CHECK(IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0) ==
        D3D_OK);
  CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, stride) == D3D_OK);
}

/* Tests the vertex shaders: a matrix, the colors and a relative
 * address. */
static void test_vertex_shaders(IDirect3DDevice8 *dev) {
  static const DWORD decl[] = {D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3),
                               D3DVSD_REG(5, D3DVSDT_D3DCOLOR), D3DVSD_END()};
  /* m4x4 oPos, v0, c0; mov oD0, v5 */
  static const DWORD vs1[] = {D3DVS_VERSION(1, 1),
                              D3DSIO_M4x4, T_DST(D3DSPR_RASTOUT, 0, T_ALL),
                              T_SRC(D3DSPR_INPUT, 0), T_SRC(D3DSPR_CONST, 0),
                              D3DSIO_MOV, T_DST(D3DSPR_ATTROUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 5),
                              D3DSIO_END};
  /* mov oPos, v0; mov a0.x, c4.x; mov oD0, c[a0.x + 5] */
  static const DWORD vs2[] = {D3DVS_VERSION(1, 1),
                              D3DSIO_MOV, T_DST(D3DSPR_RASTOUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
                              D3DSIO_MOV, T_DST(D3DSPR_ADDR, 0, 1),
                              (T_SRC(D3DSPR_CONST, 4) & ~D3DSP_SWIZZLE_MASK) | D3DVS_X_X |
                                  D3DVS_Y_X | D3DVS_Z_X | D3DVS_W_X,
                              D3DSIO_MOV, T_DST(D3DSPR_ATTROUT, 0, T_ALL),
                              T_SRC(D3DSPR_CONST, 5) | D3DVS_ADDRMODE_RELATIVE,
                              D3DSIO_END};
  static const float mat[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  static const float c4[12] = {1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1}; /* c4, c5, c6 */
  struct {
    float x, y, z;
    DWORD c;
  } v[4];
  DWORD h1 = 0, h2 = 0, size = 0;
  D3DCAPS8 caps;
  int i;
  CHECK(IDirect3DDevice8_GetDeviceCaps(dev, &caps) == D3D_OK);
  CHECK(caps.VertexShaderVersion == D3DVS_VERSION(1, 1));
  CHECK(caps.PixelShaderVersion == D3DPS_VERSION(1, 4));
  /* The left half of the clip space. */
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? 0.0f : -1.0f;
    v[i].y = i & 2 ? -1.0f : 1.0f;
    v[i].z = 0.5f;
    v[i].c = 0xFF00FF00;
  }
  CHECK(IDirect3DDevice8_CreateVertexShader(dev, decl, vs1, &h1, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_CreateVertexShader(dev, decl, vs2, &h2, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_GetVertexShaderFunction(dev, h1, NULL, &size) == D3D_OK);
  CHECK(size == sizeof(vs1));
  CHECK(IDirect3DDevice8_SetVertexShaderConstant(dev, 0, mat, 4) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShaderConstant(dev, 4, c4, 3) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, h1) == D3D_OK);
  draw_quad(dev, v, sizeof(v[0]));
  CHECK(back_pixel(dev, 10, 30) == 0x00FF00);
  CHECK(back_pixel(dev, 50, 30) == 0x000000);
  /* c[a0.x + 5] with a0.x = 1 is c6: blue. */
  CHECK(IDirect3DDevice8_SetVertexShader(dev, h2) == D3D_OK);
  draw_quad(dev, v, sizeof(v[0]));
  CHECK(back_pixel(dev, 10, 30) == 0x0000FF);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice8_DeleteVertexShader(dev, h1) == D3D_OK);
  CHECK(IDirect3DDevice8_DeleteVertexShader(dev, h2) == D3D_OK);
}

/* Tests the pixel shaders: ps_1_1 (texture, modifiers) and ps_1_4
 * (texcrd, def, cnd). */
static void test_pixel_shaders(IDirect3DDevice8 *dev) {
  /* tex t0; mul r0, t0, v0 */
  static const DWORD ps1[] = {D3DPS_VERSION(1, 1),
                              D3DSIO_TEX, T_DST(D3DSPR_TEXTURE, 0, T_ALL),
                              D3DSIO_MUL, T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEXTURE, 0),
                              T_SRC(D3DSPR_INPUT, 0),
                              D3DSIO_END};
  /* mov r0, 1 - v0 */
  static const DWORD ps2[] = {D3DPS_VERSION(1, 1),
                              D3DSIO_MOV, T_DST(D3DSPR_TEMP, 0, T_ALL),
                              T_SRC(D3DSPR_INPUT, 0) | D3DSPSM_COMP,
                              D3DSIO_END};
  /* def c0, 1, 0, 0, 1; def c1, 0, 0, 1, 1; texcrd r0.rgb, t0;
   * cnd r0, r0.r, c0, c1 */
  static const DWORD ps3[] = {D3DPS_VERSION(1, 4),
                              D3DSIO_DEF, T_DST(D3DSPR_CONST, 0, T_ALL), 0x3F800000, 0, 0,
                              0x3F800000,
                              D3DSIO_DEF, T_DST(D3DSPR_CONST, 1, T_ALL), 0, 0, 0x3F800000,
                              0x3F800000,
                              D3DSIO_TEXCOORD, T_DST(D3DSPR_TEMP, 0, 7), T_SRC(D3DSPR_TEXTURE, 0),
                              D3DSIO_CND, T_DST(D3DSPR_TEMP, 0, T_ALL),
                              (T_SRC(D3DSPR_TEMP, 0) & ~D3DSP_SWIZZLE_MASK) | D3DSP_REPLICATERED,
                              T_SRC(D3DSPR_CONST, 0), T_SRC(D3DSPR_CONST, 1),
                              D3DSIO_END};
  /* An opcode of the vertex shaders. */
  static const DWORD bad[] = {D3DPS_VERSION(1, 1),
                              D3DSIO_RCP, T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
                              D3DSIO_END};
  struct {
    float x, y, z, rhw;
    DWORD c;
    float u, v;
  } v[4];
  IDirect3DTexture8 *t = NULL;
  D3DLOCKED_RECT lr;
  DWORD h1 = 0, h2 = 0, h3 = 0, h = 0, size = 0;
  int i, x, y;
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? (float)RT : 0.0f;
    v[i].y = i & 2 ? (float)RT : 0.0f;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].c = 0xFF808080;
    v[i].u = i & 1 ? 1.0f : 0.0f;
    v[i].v = i & 2 ? 1.0f : 0.0f;
  }
  CHECK(IDirect3DDevice8_CreatePixelShader(dev, bad, &h) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_CreatePixelShader(dev, ps1, &h1) == D3D_OK);
  CHECK(IDirect3DDevice8_CreatePixelShader(dev, ps2, &h2) == D3D_OK);
  CHECK(IDirect3DDevice8_CreatePixelShader(dev, ps3, &h3) == D3D_OK);
  CHECK(IDirect3DDevice8_GetPixelShaderFunction(dev, h3, NULL, &size) == D3D_OK);
  CHECK(size == sizeof(ps3));
  CHECK(IDirect3DDevice8_CreateTexture(dev, 4, 4, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t) ==
        D3D_OK);
  if (!t)
    return;
  CHECK(IDirect3DTexture8_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (y = 0; y < 4; y++)
    for (x = 0; x < 4; x++)
      ((DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = 0xFF0080FF;
  CHECK(IDirect3DTexture8_UnlockRect(t, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_SetTexture(dev, 0, (IDirect3DBaseTexture8 *)t) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF | D3DFVF_TEX1) == D3D_OK);
  /* The texture times the diffuse color. */
  CHECK(IDirect3DDevice8_SetPixelShader(dev, h1) == D3D_OK);
  draw_quad(dev, v, sizeof(v[0]));
  CHECK(near_color(back_pixel(dev, 30, 30), 0x004080));
  /* 1 - 0x80 = 0x7F. */
  CHECK(IDirect3DDevice8_SetPixelShader(dev, h2) == D3D_OK);
  draw_quad(dev, v, sizeof(v[0]));
  CHECK(near_color(back_pixel(dev, 30, 30), 0x7F7F7F));
  /* Red where u > 0.5, else blue. */
  CHECK(IDirect3DDevice8_SetPixelShader(dev, h3) == D3D_OK);
  draw_quad(dev, v, sizeof(v[0]));
  CHECK(back_pixel(dev, 10, 30) == 0x0000FF);
  CHECK(back_pixel(dev, 54, 30) == 0xFF0000);
  CHECK(IDirect3DDevice8_SetPixelShader(dev, 0) == D3D_OK);
  CHECK(IDirect3DDevice8_DeletePixelShader(dev, h2) == D3D_OK);
  CHECK(IDirect3DDevice8_DeletePixelShader(dev, h2) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice8_SetTexture(dev, 0, NULL) == D3D_OK);
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
  IDirect3DTexture8_Release(t);
  /* The device frees h1 and h3. */
}

/* Short names of the shader tokens for the coverage tests. */
#define S_R(n) T_SRC(D3DSPR_TEMP, n)
#define S_V(n) T_SRC(D3DSPR_INPUT, n)
#define S_C(n) T_SRC(D3DSPR_CONST, n)
#define S_T(n) T_SRC(D3DSPR_TEXTURE, n)
#define D_R(n) T_DST(D3DSPR_TEMP, n, T_ALL)
#define D_T(n) T_DST(D3DSPR_TEXTURE, n, T_ALL)
#define S_X(s) (((s) & ~D3DSP_SWIZZLE_MASK) | D3DSP_REPLICATERED) /* .x */
#define S_W(s) (((s) & ~D3DSP_SWIZZLE_MASK) | D3DSP_REPLICATEALPHA) /* .w */

/* Tests that softgl accepts the programs of all the instructions: each
 * shader must draw. */
static void test_shader_coverage(IDirect3DDevice8 *dev) {
  static const DWORD ps11a[] = {
      D3DPS_VERSION(1, 1), D3DSIO_TEX, D_T(0), D3DSIO_TEXBEM, D_T(1), S_T(0),
      D3DSIO_TEXBEML, D_T(2), S_T(0), D3DSIO_TEXREG2AR, D_T(3), S_T(0),
      D3DSIO_ADD, D_R(0), S_T(1), S_T(2), D3DSIO_ADD, D_R(0), S_R(0), S_T(3), D3DSIO_END};
  static const DWORD ps11b[] = {
      D3DPS_VERSION(1, 1), D3DSIO_TEXCOORD, D_T(0), D3DSIO_TEXM3x2PAD, D_T(1), S_T(0),
      D3DSIO_TEXM3x2TEX, D_T(2), S_T(0), D3DSIO_TEXREG2GB, D_T(3), S_T(2),
      D3DSIO_MOV, D_R(0), S_T(3), D3DSIO_END};
  static const DWORD ps11c[] = {
      D3DPS_VERSION(1, 1), D3DSIO_TEX, D_T(0), D3DSIO_TEXM3x3PAD, D_T(1), S_T(0),
      D3DSIO_TEXM3x3PAD, D_T(2), S_T(0), D3DSIO_TEXM3x3SPEC, D_T(3), S_T(0), S_C(0),
      D3DSIO_MOV, D_R(0), S_T(3), D3DSIO_END};
  static const DWORD ps11d[] = {
      D3DPS_VERSION(1, 1), D3DSIO_TEX, D_T(0), D3DSIO_TEXM3x3PAD, D_T(1), S_T(0),
      D3DSIO_TEXM3x3PAD, D_T(2), S_T(0), D3DSIO_TEXM3x3VSPEC, D_T(3), S_T(0),
      D3DSIO_MOV, D_R(0), S_T(3), D3DSIO_END};
  /* The modifiers, a co-issued pair, cnd, lrp and dp3. */
  static const DWORD ps11e[] = {
      D3DPS_VERSION(1, 1), D3DSIO_TEXKILL, D_T(0),
      D3DSIO_MUL, D_R(0) | D3DSPDM_SATURATE | (2u << D3DSP_DSTSHIFT_SHIFT),
      S_V(0) | D3DSPSM_SIGN, S_C(0) | D3DSPSM_BIAS,
      D3DSIO_MOV | D3DSI_COISSUE, T_DST(D3DSPR_TEMP, 0, 8), S_C(1) | D3DSPSM_COMP,
      D3DSIO_CND, D_R(1), S_W(S_R(0)), S_V(0) | D3DSPSM_NEG, S_V(1) | D3DSPSM_BIASNEG,
      D3DSIO_LRP, D_R(0) | (15u << D3DSP_DSTSHIFT_SHIFT), S_R(1), S_V(0) | D3DSPSM_SIGNNEG, S_V(1),
      D3DSIO_DP3, D_R(1), S_R(0), S_C(2), D3DSIO_MAD, D_R(0), S_R(0), S_R(1), S_C(3),
      D3DSIO_END};
  static const DWORD ps12[] = {
      D3DPS_VERSION(1, 2), D3DSIO_TEX, D_T(0), D3DSIO_TEXDP3TEX, D_T(1), S_T(0),
      D3DSIO_TEXREG2RGB, D_T(2), S_T(0), D3DSIO_TEXDP3, D_T(3), S_T(0),
      D3DSIO_DP4, D_R(1), S_T(1), S_T(2), D3DSIO_MAD, D_R(0), S_T(1), S_T(2), S_T(3),
      D3DSIO_END};
  static const DWORD ps13[] = {
      D3DPS_VERSION(1, 3), D3DSIO_TEXCOORD, D_T(0), D3DSIO_TEXM3x3PAD, D_T(1), S_T(0),
      D3DSIO_TEXM3x3PAD, D_T(2), S_T(0), D3DSIO_TEXM3x3, D_T(3), S_T(0),
      D3DSIO_CMP, D_R(0), S_T(3), S_V(0), S_V(1), D3DSIO_END};
  static const DWORD ps13d[] = {
      D3DPS_VERSION(1, 3), D3DSIO_TEXCOORD, D_T(0), D3DSIO_TEXM3x2PAD, D_T(1), S_T(0),
      D3DSIO_TEXM3x2DEPTH, D_T(2), S_T(0), D3DSIO_MOV, D_R(0), S_V(0), D3DSIO_END};
  /* texld, texcrd with _dw, bem, phase, texld of a register, cmp,
   * texkill and texdepth. */
  static const DWORD ps14[] = {
      D3DPS_VERSION(1, 4), D3DSIO_TEX, D_R(0), S_T(0),
      D3DSIO_TEXCOORD, T_DST(D3DSPR_TEMP, 1, 7), S_T(1) | D3DSPSM_DW,
      D3DSIO_BEM, T_DST(D3DSPR_TEMP, 2, 3), S_R(1), S_R(0),
      D3DSIO_PHASE, D3DSIO_TEX, D_R(3), S_R(2), D3DSIO_TEX, D_R(4), S_T(2) | D3DSPSM_DZ,
      D3DSIO_TEXKILL, S_R(1),
      D3DSIO_MOV, D_R(5), S_R(4) | D3DSPSM_X2,
      D3DSIO_TEXDEPTH, D_R(5),
      D3DSIO_CMP, D_R(0), S_R(3) | D3DSPSM_X2NEG, S_R(4), S_V(0), D3DSIO_END};
  /* All the arithmetic of vs_1_1 and all the outputs. */
  static const DWORD vs11[] = {
      D3DVS_VERSION(1, 1),
      D3DSIO_MOV, T_DST(D3DSPR_RASTOUT, 0, T_ALL), S_V(0),
      D3DSIO_ADD, D_R(0), S_V(0), S_C(4) | D3DSPSM_NEG,
      D3DSIO_SUB, D_R(1), S_R(0), S_C(5),
      D3DSIO_MAD, D_R(2), S_R(0), S_R(1), S_V(3),
      D3DSIO_MUL, D_R(3), S_R(2), S_C(6),
      D3DSIO_DP3, D_R(4), S_R(3), S_V(3), D3DSIO_DP4, D_R(5), S_R(3), S_C(7),
      D3DSIO_RCP, T_DST(D3DSPR_TEMP, 6, 1), S_W(S_R(5)),
      D3DSIO_RSQ, T_DST(D3DSPR_TEMP, 6, 2), S_X(S_R(4)),
      D3DSIO_MIN, D_R(7), S_R(6), S_C(8), D3DSIO_MAX, D_R(8), S_R(7), S_C(9),
      D3DSIO_SLT, D_R(9), S_R(8), S_C(10), D3DSIO_SGE, D_R(10), S_R(8), S_C(10),
      D3DSIO_EXP, T_DST(D3DSPR_TEMP, 11, 1), S_X(S_R(9)),
      D3DSIO_LOG, T_DST(D3DSPR_TEMP, 11, 2), S_X(S_R(10)),
      D3DSIO_EXPP, D_R(0), S_X(S_R(11)), D3DSIO_LOGP, D_R(1), S_X(S_R(11)),
      D3DSIO_LIT, D_R(2), S_R(0), D3DSIO_DST, D_R(3), S_R(1), S_R(2),
      D3DSIO_FRC, D_R(4), S_R(3),
      D3DSIO_M4x3, T_DST(D3DSPR_TEMP, 5, 7), S_R(4), S_C(12),
      D3DSIO_M3x4, D_R(6), S_R(5), S_C(16), D3DSIO_M3x3, T_DST(D3DSPR_TEMP, 7, 7), S_R(6),
      S_C(20), D3DSIO_M3x2, T_DST(D3DSPR_TEMP, 8, 3), S_R(7), S_C(24),
      D3DSIO_MOV, T_DST(D3DSPR_ADDR, 0, 1), S_X(S_R(8)),
      D3DSIO_MOV, T_DST(D3DSPR_ATTROUT, 1, T_ALL), S_C(70) | D3DVS_ADDRMODE_RELATIVE,
      D3DSIO_MOV, T_DST(D3DSPR_ATTROUT, 0, T_ALL), S_R(8),
      D3DSIO_MOV, T_DST(D3DSPR_TEXCRDOUT, 0, T_ALL), S_V(7),
      D3DSIO_MOV, T_DST(D3DSPR_RASTOUT, 1, 1), S_X(S_R(2)),
      D3DSIO_MOV, T_DST(D3DSPR_RASTOUT, 2, 1), S_X(S_R(3)),
      D3DSIO_NOP, D3DSIO_END};
  static const DWORD decl[] = {D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3),
                               D3DVSD_REG(3, D3DVSDT_FLOAT3), D3DVSD_REG(7, D3DVSDT_SHORT2),
                               D3DVSD_END()};
  static const DWORD *const pss[] = {ps11a, ps11b, ps11c, ps11d, ps11e,
                                     ps12,  ps13,  ps13d, ps14};
  struct {
    float x, y, z, rhw;
    DWORD c;
    float u, v;
  } v[4];
  struct {
    float x, y, z, nx, ny, nz;
    short s[2];
  } w[4];
  DWORD h = 0;
  size_t i;
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? (float)RT : 0.0f;
    v[i].y = i & 2 ? (float)RT : 0.0f;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].c = 0xFF808080;
    v[i].u = v[i].v = 0.5f;
    memset(&w[i], 0, sizeof(w[i]));
    w[i].x = i & 1 ? 1.0f : -1.0f;
    w[i].y = i & 2 ? -1.0f : 1.0f;
  }
  CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF | D3DFVF_TEX1) == D3D_OK);
  for (i = 0; i < sizeof(pss) / sizeof(pss[0]); i++) {
    h = 0;
    CHECK(IDirect3DDevice8_CreatePixelShader(dev, pss[i], &h) == D3D_OK);
    if (!h)
      continue;
    CHECK(IDirect3DDevice8_SetPixelShader(dev, h) == D3D_OK);
    CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
          D3D_OK);
    CHECK(IDirect3DDevice8_SetPixelShader(dev, 0) == D3D_OK);
    CHECK(IDirect3DDevice8_DeletePixelShader(dev, h) == D3D_OK);
  }
  h = 0;
  CHECK(IDirect3DDevice8_CreateVertexShader(dev, decl, vs11, &h, 0) == D3D_OK);
  if (h) {
    CHECK(IDirect3DDevice8_SetVertexShader(dev, h) == D3D_OK);
    CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, w, sizeof(w[0])) ==
          D3D_OK);
    CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGENABLE, TRUE) == D3D_OK);
    CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, w, sizeof(w[0])) ==
          D3D_OK);
    CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGTABLEMODE, D3DFOG_LINEAR) == D3D_OK);
    CHECK(IDirect3DDevice8_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, w, sizeof(w[0])) ==
          D3D_OK);
    CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGTABLEMODE, D3DFOG_NONE) == D3D_OK);
    CHECK(IDirect3DDevice8_SetRenderState(dev, D3DRS_FOGENABLE, FALSE) == D3D_OK);
    CHECK(IDirect3DDevice8_SetVertexShader(dev, TL_FVF) == D3D_OK);
    CHECK(IDirect3DDevice8_DeleteVertexShader(dev, h) == D3D_OK);
  }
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
  static const DWORD ps[] = {0xFFFF0200, 0x0000FFFF}; /* ps_2_0: not in Direct3D 8 */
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
    test_vertex_shaders(dev);
    test_pixel_shaders(dev);
    test_shader_coverage(dev);
    test_targets(dev);
    test_state_blocks(dev);
    test_misc(dev);
    CHECK(IDirect3DDevice8_Release(dev) == 0);
  }
  CHECK(IDirect3D8_Release(d3d) == 0);
  return DONE("d3d8");
}
