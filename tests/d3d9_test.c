/* d3d9_test.c - tests of softgfx Direct3D 9 with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <d3d9.h>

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

/* The tokens of the shaders. */
#define T_DST(type, n, mask)                                                                       \
  (0x80000000UL | (((DWORD)(type) & 7) << 28) | (((DWORD)(type) & 0x18) << 8) |                   \
   ((DWORD)(mask) << 16) | (n))
#define T_SRC(type, n)                                                                             \
  (0x80000000UL | (((DWORD)(type) & 7) << 28) | (((DWORD)(type) & 0x18) << 8) |                   \
   D3DSP_NOSWIZZLE | (n))
#define T_ALL 15
#define T_DCL(usage, index) (0x80000000UL | (DWORD)(usage) | ((DWORD)(index) << 16))

/* Gives the pixel (x, y) of a 32-bit surface without its alpha. */
static DWORD pixel(IDirect3DSurface9 *s, int x, int y) {
  D3DLOCKED_RECT lr;
  DWORD v;
  if (IDirect3DSurface9_LockRect(s, &lr, NULL, D3DLOCK_READONLY) != D3D_OK)
    return 0xDEAD;
  v = ((const DWORD *)(const void *)((const BYTE *)lr.pBits + (long)y * lr.Pitch))[x];
  IDirect3DSurface9_UnlockRect(s);
  return v & 0xFFFFFF;
}

/* Gives the pixel (x, y) of the back buffer. */
static DWORD back_pixel(IDirect3DDevice9 *dev, int x, int y) {
  IDirect3DSurface9 *bb = NULL;
  DWORD v;
  if (IDirect3DDevice9_GetBackBuffer(dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb) != D3D_OK)
    return 0xDEAD;
  v = pixel(bb, x, y);
  IDirect3DSurface9_Release(bb);
  return v;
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

/* Clears to black and draws the quad v of transformed vertices. */
static void draw_tl(IDirect3DDevice9 *dev, const tl_vertex *v) {
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0) ==
        D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
}

/* Tests the Direct3D 9 object. */
static void test_object(IDirect3D9 *d3d) {
  D3DADAPTER_IDENTIFIER9 id;
  D3DCAPS9 caps;
  D3DDISPLAYMODE m;
  CHECK(IDirect3D9_GetAdapterCount(d3d) == 1);
  CHECK(IDirect3D9_GetAdapterIdentifier(d3d, 0, 0, &id) == D3D_OK);
  CHECK(strcmp(id.Driver, "softgfx") == 0);
  CHECK(IDirect3D9_GetAdapterIdentifier(d3d, 1, 0, &id) == D3DERR_INVALIDCALL);
  CHECK(IDirect3D9_GetAdapterDisplayMode(d3d, 0, &m) == D3D_OK);
  CHECK(m.Width > 0 && m.Height > 0);
  CHECK(IDirect3D9_GetAdapterModeCount(d3d, 0, D3DFMT_X8R8G8B8) > 0);
  CHECK(IDirect3D9_EnumAdapterModes(d3d, 0, D3DFMT_X8R8G8B8, 0, &m) == D3D_OK);
  CHECK(IDirect3D9_GetDeviceCaps(d3d, 0, D3DDEVTYPE_HAL, &caps) == D3D_OK);
  CHECK(caps.MaxStreams == 16);
  CHECK(caps.VertexShaderVersion == D3DVS_VERSION(3, 0));
  CHECK(caps.PixelShaderVersion == D3DPS_VERSION(3, 0));
  CHECK(caps.MaxVertexShaderConst == 256 && caps.PS20Caps.NumTemps == 32);
  CHECK(caps.RasterCaps & D3DPRASTERCAPS_SCISSORTEST);
  CHECK(caps.StencilCaps & D3DSTENCILCAPS_TWOSIDED);
  CHECK(caps.NumSimultaneousRTs == 4);
  CHECK(IDirect3D9_CheckDeviceType(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8,
                                   TRUE) == D3D_OK);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE,
                                     D3DFMT_DXT1) == D3D_OK);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DUSAGE_AUTOGENMIPMAP,
                                     D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) == D3D_OK);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DUSAGE_AUTOGENMIPMAP,
                                     D3DRTYPE_TEXTURE, D3DFMT_DXT1) == D3DOK_NOAUTOGEN);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                     D3DUSAGE_QUERY_VERTEXTEXTURE, D3DRTYPE_TEXTURE,
                                     D3DFMT_A8R8G8B8) == D3DERR_NOTAVAILABLE);
  CHECK(IDirect3D9_CheckDeviceMultiSampleType(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, TRUE,
                                              D3DMULTISAMPLE_2_SAMPLES, NULL) ==
        D3DERR_NOTAVAILABLE);
  CHECK(IDirect3D9_CheckDepthStencilMatch(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                          D3DFMT_X8R8G8B8, D3DFMT_D24S8) == D3D_OK);
}

/* Fills the present parameters of a windowed back buffer of RT x RT
 * with a depth stencil buffer. */
static void make_params(D3DPRESENT_PARAMETERS *pp) {
  memset(pp, 0, sizeof(*pp));
  pp->BackBufferWidth = RT;
  pp->BackBufferHeight = RT;
  pp->BackBufferFormat = D3DFMT_X8R8G8B8;
  pp->BackBufferCount = 1;
  pp->SwapEffect = D3DSWAPEFFECT_DISCARD;
  pp->Windowed = TRUE;
  pp->EnableAutoDepthStencil = TRUE;
  pp->AutoDepthStencilFormat = D3DFMT_D24S8;
  pp->Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
}

/* Makes the device of the tests. */
static IDirect3DDevice9 *make_device(IDirect3D9 *d3d) {
  D3DPRESENT_PARAMETERS pp;
  IDirect3DDevice9 *dev = NULL;
  make_params(&pp);
  CHECK(IDirect3D9_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, NULL, 0, &pp, &dev) ==
        D3DERR_INVALIDCALL);
  CHECK(IDirect3D9_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, NULL,
                                D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev) == D3D_OK);
  return dev;
}

/* Tests clears, FVF draws, the swap chain and the scene. */
static void test_draws(IDirect3DDevice9 *dev) {
  tl_vertex v[4];
  IDirect3DSwapChain9 *sc = NULL;
  D3DPRESENT_PARAMETERS pp;
  DWORD fvf = 0;
  CHECK(IDirect3DDevice9_GetNumberOfSwapChains(dev) == 1);
  CHECK(IDirect3DDevice9_GetSwapChain(dev, 0, &sc) == D3D_OK);
  if (sc) {
    CHECK(IDirect3DSwapChain9_GetPresentParameters(sc, &pp) == D3D_OK);
    CHECK(pp.BackBufferWidth == RT);
    IDirect3DSwapChain9_Release(sc);
  }
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF0000, 1.0f,
                               0) == D3D_OK);
  CHECK(back_pixel(dev, 5, 5) == 0xFF0000);
  CHECK(IDirect3DDevice9_BeginScene(dev) == D3D_OK);
  CHECK(IDirect3DDevice9_BeginScene(dev) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_LIGHTING, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_GetFVF(dev, &fvf) == D3D_OK && fvf == TL_FVF);
  quad(v, 0, 0, RT / 2, RT / 2, 0x00FF00);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(IDirect3DDevice9_EndScene(dev) == D3D_OK);
  CHECK(back_pixel(dev, 5, 5) == 0x00FF00);
  CHECK(back_pixel(dev, 50, 50) == 0xFF0000);
  CHECK(IDirect3DDevice9_Present(dev, NULL, NULL, NULL, NULL) == D3D_OK);
}

/* Tests vertex and index buffers, the stream offset and a negative base
 * vertex index. */
static void test_buffers(IDirect3DDevice9 *dev) {
  static const WORD idx[12] = {0, 1, 2, 2, 1, 3, 4, 5, 6, 6, 5, 7};
  IDirect3DVertexBuffer9 *vb = NULL, *got = NULL;
  IDirect3DIndexBuffer9 *ib = NULL;
  UINT offset = 0, stride = 0;
  void *p;
  tl_vertex v[8];
  quad(v, 0, 0, RT, RT, 0x0000FF);
  quad(v + 4, 0, 0, RT, RT, 0xFFFF00);
  CHECK(IDirect3DDevice9_CreateVertexBuffer(dev, sizeof(v), D3DUSAGE_WRITEONLY, TL_FVF,
                                            D3DPOOL_MANAGED, &vb, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateIndexBuffer(dev, sizeof(idx), D3DUSAGE_WRITEONLY, D3DFMT_INDEX16,
                                           D3DPOOL_MANAGED, &ib, NULL) == D3D_OK);
  if (!vb || !ib)
    return;
  CHECK(IDirect3DVertexBuffer9_Lock(vb, 0, 0, &p, 0) == D3D_OK);
  memcpy(p, v, sizeof(v));
  CHECK(IDirect3DVertexBuffer9_Unlock(vb) == D3D_OK);
  CHECK(IDirect3DIndexBuffer9_Lock(ib, 0, 0, &p, 0) == D3D_OK);
  memcpy(p, idx, sizeof(idx));
  CHECK(IDirect3DIndexBuffer9_Unlock(ib) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  /* The stream offset selects the second quad. */
  CHECK(IDirect3DDevice9_SetStreamSource(dev, 0, vb, 4 * sizeof(tl_vertex), sizeof(tl_vertex)) ==
        D3D_OK);
  CHECK(IDirect3DDevice9_GetStreamSource(dev, 0, &got, &offset, &stride) == D3D_OK);
  CHECK(got == vb && offset == 4 * sizeof(tl_vertex) && stride == sizeof(tl_vertex));
  if (got)
    IDirect3DVertexBuffer9_Release(got);
  CHECK(IDirect3DDevice9_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 0, 2) == D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0xFFFF00);
  /* Base vertex 4 with stream offset 0 also selects the second quad. */
  CHECK(IDirect3DDevice9_SetStreamSource(dev, 0, vb, 0, sizeof(tl_vertex)) == D3D_OK);
  CHECK(IDirect3DDevice9_SetIndices(dev, ib) == D3D_OK);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 4, 0, 4, 0, 2) == D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0xFFFF00);
  /* A negative base vertex: indices 4 to 7 select the first quad. */
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, -4, 4, 4, 6, 2) == D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0x0000FF);
  CHECK(IDirect3DDevice9_SetStreamSource(dev, 0, NULL, 0, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_SetIndices(dev, NULL) == D3D_OK);
  CHECK(IDirect3DVertexBuffer9_Release(vb) == 0);
  CHECK(IDirect3DIndexBuffer9_Release(ib) == 0);
}

/* Tests a vertex declaration of two streams. */
static void test_declaration(IDirect3DDevice9 *dev) {
  static const D3DVERTEXELEMENT9 elems[] = {
      {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITIONT, 0},
      {1, 0, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
      D3DDECL_END()};
  static const D3DVERTEXELEMENT9 bad[] = {
      {0, 0, 99, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0}, D3DDECL_END()};
  IDirect3DVertexDeclaration9 *decl = NULL, *got = NULL, *fvf = NULL;
  D3DVERTEXELEMENT9 out[MAXD3DDECLLENGTH];
  UINT n = 0;
  float pos[16];
  DWORD col[4] = {0xFF00FFFF, 0xFF00FFFF, 0xFF00FFFF, 0xFF00FFFF};
  int i;
  for (i = 0; i < 4; i++) {
    pos[i * 4 + 0] = i & 1 ? (float)RT : 0.0f;
    pos[i * 4 + 1] = i & 2 ? (float)RT : 0.0f;
    pos[i * 4 + 2] = 0.5f;
    pos[i * 4 + 3] = 1.0f;
  }
  CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev, bad, &decl) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev, elems, &decl) == D3D_OK);
  if (!decl)
    return;
  CHECK(IDirect3DVertexDeclaration9_GetDeclaration(decl, NULL, &n) == D3D_OK && n == 3);
  CHECK(IDirect3DVertexDeclaration9_GetDeclaration(decl, out, &n) == D3D_OK);
  CHECK(out[1].Usage == D3DDECLUSAGE_COLOR && out[2].Stream == 0xFF);
  CHECK(IDirect3DDevice9_SetVertexDeclaration(dev, decl) == D3D_OK);
  CHECK(IDirect3DDevice9_GetVertexDeclaration(dev, &got) == D3D_OK && got == decl);
  if (got)
    IDirect3DVertexDeclaration9_Release(got);
  /* Two streams need buffers: draw with a vertex buffer in each. */
  {
    IDirect3DVertexBuffer9 *b0 = NULL, *b1 = NULL;
    void *p;
    CHECK(IDirect3DDevice9_CreateVertexBuffer(dev, sizeof(pos), 0, 0, D3DPOOL_SYSTEMMEM, &b0,
                                              NULL) == D3D_OK);
    CHECK(IDirect3DDevice9_CreateVertexBuffer(dev, sizeof(col), 0, 0, D3DPOOL_SYSTEMMEM, &b1,
                                              NULL) == D3D_OK);
    if (b0 && b1) {
      IDirect3DVertexBuffer9_Lock(b0, 0, 0, &p, 0);
      memcpy(p, pos, sizeof(pos));
      IDirect3DVertexBuffer9_Unlock(b0);
      IDirect3DVertexBuffer9_Lock(b1, 0, 0, &p, 0);
      memcpy(p, col, sizeof(col));
      IDirect3DVertexBuffer9_Unlock(b1);
      CHECK(IDirect3DDevice9_SetStreamSource(dev, 0, b0, 0, 16) == D3D_OK);
      CHECK(IDirect3DDevice9_SetStreamSource(dev, 1, b1, 0, 4) == D3D_OK);
      CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
      CHECK(IDirect3DDevice9_DrawPrimitive(dev, D3DPT_TRIANGLESTRIP, 0, 2) == D3D_OK);
      CHECK(back_pixel(dev, 30, 30) == 0x00FFFF);
      IDirect3DDevice9_SetStreamSource(dev, 0, NULL, 0, 0);
      IDirect3DDevice9_SetStreamSource(dev, 1, NULL, 0, 0);
    }
    if (b0)
      IDirect3DVertexBuffer9_Release(b0);
    if (b1)
      IDirect3DVertexBuffer9_Release(b1);
  }
  /* SetFVF replaces the declaration with one made from the FVF code. */
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_GetVertexDeclaration(dev, &fvf) == D3D_OK);
  CHECK(fvf != NULL && fvf != decl);
  if (fvf) {
    CHECK(IDirect3DVertexDeclaration9_GetDeclaration(fvf, out, &n) == D3D_OK);
    CHECK(n == 3 && out[0].Usage == D3DDECLUSAGE_POSITIONT && out[1].Offset == 16);
    IDirect3DVertexDeclaration9_Release(fvf);
  }
  /* The device keeps no reference to a released declaration. */
  CHECK(IDirect3DVertexDeclaration9_Release(decl) == 0);
}

/* Tests a vs_1_1 shader with dcl tokens and a ps_1_1 shader. */
static void test_shaders(IDirect3DDevice9 *dev) {
  static const D3DVERTEXELEMENT9 elems[] = {
      {0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
      {0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
      D3DDECL_END()};
  /* dcl_position v3; dcl_color v7; m4x4 oPos, v3, c0; mov oD0, v7 */
  static const DWORD vs[] = {D3DVS_VERSION(1, 1),
                             D3DSIO_DCL, T_DCL(D3DDECLUSAGE_POSITION, 0),
                             T_DST(D3DSPR_INPUT, 3, T_ALL),
                             D3DSIO_DCL, T_DCL(D3DDECLUSAGE_COLOR, 0),
                             T_DST(D3DSPR_INPUT, 7, T_ALL),
                             D3DSIO_M4x4, T_DST(D3DSPR_RASTOUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 3),
                             T_SRC(D3DSPR_CONST, 0),
                             D3DSIO_MOV, T_DST(D3DSPR_ATTROUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 7),
                             D3DSIO_END};
  /* mov r0, 1 - v0 */
  static const DWORD ps[] = {D3DPS_VERSION(1, 1),
                             D3DSIO_MOV, T_DST(D3DSPR_TEMP, 0, T_ALL),
                             T_SRC(D3DSPR_INPUT, 0) | D3DSPSM_COMP,
                             D3DSIO_END};
  static const DWORD ps20[] = {D3DPS_VERSION(4, 0), D3DSIO_END};
  static const float mat[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  struct {
    float x, y, z;
    DWORD c;
  } v[4];
  IDirect3DVertexDeclaration9 *decl = NULL;
  IDirect3DVertexShader9 *vsh = NULL, *got = NULL;
  IDirect3DPixelShader9 *psh = NULL, *bad = NULL;
  UINT size = 0;
  float r[16];
  BOOL b[2] = {TRUE, FALSE}, rb[2];
  int iv[4] = {1, 2, 3, 4}, ri[4];
  int i;
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? 0.0f : -1.0f;
    v[i].y = i & 2 ? -1.0f : 1.0f;
    v[i].z = 0.5f;
    v[i].c = 0xFF00FF00;
  }
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps20, &bad) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev, elems, &decl) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateVertexShader(dev, vs, &vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps, &psh) == D3D_OK);
  if (!decl || !vsh || !psh)
    return;
  CHECK(IDirect3DVertexShader9_GetFunction(vsh, NULL, &size) == D3D_OK && size == sizeof(vs));
  CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev, 0, mat, 4) == D3D_OK);
  CHECK(IDirect3DDevice9_GetVertexShaderConstantF(dev, 0, r, 4) == D3D_OK && r[5] == 1.0f);
  CHECK(IDirect3DDevice9_SetVertexShaderConstantB(dev, 0, b, 2) == D3D_OK);
  CHECK(IDirect3DDevice9_GetVertexShaderConstantB(dev, 0, rb, 2) == D3D_OK && rb[0] && !rb[1]);
  CHECK(IDirect3DDevice9_SetPixelShaderConstantI(dev, 1, iv, 1) == D3D_OK);
  CHECK(IDirect3DDevice9_GetPixelShaderConstantI(dev, 1, ri, 1) == D3D_OK && ri[3] == 4);
  CHECK(IDirect3DDevice9_SetVertexDeclaration(dev, decl) == D3D_OK);
  CHECK(IDirect3DDevice9_SetVertexShader(dev, vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_GetVertexShader(dev, &got) == D3D_OK && got == vsh);
  if (got)
    IDirect3DVertexShader9_Release(got);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(back_pixel(dev, 10, 30) == 0x00FF00);
  CHECK(back_pixel(dev, 50, 30) == 0x000000);
  /* The pixel shader inverts the color. */
  CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(back_pixel(dev, 10, 30) == 0xFF00FF);
  CHECK(IDirect3DDevice9_SetPixelShader(dev, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_SetVertexShader(dev, NULL) == D3D_OK);
  /* A bound object keeps no reference that the program sees. */
  CHECK(IDirect3DVertexDeclaration9_Release(decl) == 0);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DVertexShader9_Release(vsh) == 0);
  CHECK(IDirect3DPixelShader9_Release(psh) == 0);
}

/* Shader model 2 and 3: an instruction token with its length, a dcl
 * usage token, a sampler dcl token and the float 1. */
#define I2(op, n) ((DWORD)(op) | ((DWORD)(n) << D3DSI_INSTLENGTH_SHIFT))
#define DCLU(u, i) (0x80000000UL | (DWORD)(u) | ((DWORD)(i) << 16))
#define DCL2D (0x80000000UL | (DWORD)D3DSTT_2D)
#define ONE 0x3F800000UL

/* Draws a quad of the clip space x0 to x1 (y -1 to 1) with the
 * declaration decl: a position (float3) and a texture coordinate
 * (float2). */
static void draw_clip(IDirect3DDevice9 *dev, IDirect3DVertexDeclaration9 *decl, float x0,
                      float x1) {
  struct {
    float x, y, z, u, v;
  } q[4];
  int i;
  for (i = 0; i < 4; i++) {
    q[i].x = i & 1 ? x1 : x0;
    q[i].y = i & 2 ? -1.0f : 1.0f;
    q[i].z = 0.5f;
    q[i].u = i & 1 ? 1.0f : 0.0f;
    q[i].v = i & 2 ? 1.0f : 0.0f;
  }
  CHECK(IDirect3DDevice9_SetVertexDeclaration(dev, decl) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, q, sizeof(q[0])) == D3D_OK);
}

/* Tests vs_2_0 and ps_2_0: a texture read and a constant. */
static void test_sm2(IDirect3DDevice9 *dev, IDirect3DVertexDeclaration9 *decl) {
  static const DWORD vs[] = {
      D3DVS_VERSION(2, 0),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_POSITION, 0), T_DST(D3DSPR_INPUT, 0, T_ALL),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_TEXCOORD, 0), T_DST(D3DSPR_INPUT, 1, T_ALL),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_RASTOUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_TEXCRDOUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 1),
      D3DSIO_END};
  static const DWORD ps[] = {
      D3DPS_VERSION(2, 0),
      I2(D3DSIO_DCL, 2), 0x80000000UL, T_DST(D3DSPR_TEXTURE, 0, T_ALL),
      I2(D3DSIO_DCL, 2), DCL2D, T_DST(D3DSPR_SAMPLER, 0, T_ALL),
      I2(D3DSIO_TEX, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEXTURE, 0),
      T_SRC(D3DSPR_SAMPLER, 0),
      I2(D3DSIO_MUL, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0), T_SRC(D3DSPR_CONST, 0),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0),
      D3DSIO_END};
  static const float c0[4] = {0.5f, 1.0f, 1.0f, 1.0f};
  IDirect3DVertexShader9 *vsh = NULL;
  IDirect3DPixelShader9 *psh = NULL;
  IDirect3DTexture9 *t = NULL;
  D3DLOCKED_RECT lr;
  int x, y;
  CHECK(IDirect3DDevice9_CreateVertexShader(dev, vs, &vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps, &psh) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateTexture(dev, 4, 4, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &t,
                                       NULL) == D3D_OK);
  if (!vsh || !psh || !t)
    goto out;
  /* The left half of the texture is red, the right half is blue. */
  CHECK(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (y = 0; y < 4; y++)
    for (x = 0; x < 4; x++)
      ((DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = x < 2 ? 0xFF0000 : 0x0000FF;
  IDirect3DTexture9_UnlockRect(t, 0);
  CHECK(IDirect3DDevice9_SetTexture(dev, 0, (IDirect3DBaseTexture9 *)t) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MINFILTER, D3DTEXF_POINT) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT) == D3D_OK);
  CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev, 0, c0, 1) == D3D_OK);
  CHECK(IDirect3DDevice9_SetVertexShader(dev, vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  draw_clip(dev, decl, -1.0f, 1.0f);
  CHECK(near_color(back_pixel(dev, 10, 30), 0x800000));
  CHECK(back_pixel(dev, 50, 30) == 0x0000FF);
  /* vs_2_0 with the fixed function pixel pipeline: the texture. */
  CHECK(IDirect3DDevice9_SetPixelShader(dev, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) ==
        D3D_OK);
  draw_clip(dev, decl, -1.0f, 1.0f);
  CHECK(back_pixel(dev, 10, 30) == 0xFF0000);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) == D3D_OK);
  /* The fixed function vertex pipeline with ps_2_0. */
  CHECK(IDirect3DDevice9_SetVertexShader(dev, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
  {
    tex_vertex v[4];
    int i;
    for (i = 0; i < 4; i++) {
      v[i].x = i & 1 ? (float)RT : 0.0f;
      v[i].y = i & 2 ? (float)RT : 0.0f;
      v[i].z = 0.5f;
      v[i].rhw = 1.0f;
      v[i].u = i & 1 ? 1.0f : 0.0f;
      v[i].v = i & 2 ? 1.0f : 0.0f;
    }
    CHECK(IDirect3DDevice9_SetFVF(dev, TEX_FVF) == D3D_OK);
    CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
    CHECK(back_pixel(dev, 50, 30) == 0x0000FF);
    CHECK(near_color(back_pixel(dev, 10, 30), 0x800000));
  }
out:
  IDirect3DDevice9_SetPixelShader(dev, NULL);
  IDirect3DDevice9_SetVertexShader(dev, NULL);
  IDirect3DDevice9_SetTexture(dev, 0, NULL);
  IDirect3DDevice9_SetFVF(dev, TL_FVF);
  if (vsh)
    IDirect3DVertexShader9_Release(vsh);
  if (psh)
    IDirect3DPixelShader9_Release(psh);
  if (t)
    IDirect3DTexture9_Release(t);
}

/* Tests vs_3_0 and ps_3_0: rep, if with a boolean constant, a
 * subroutine, loop with aL as a relative address, setp with a
 * predicated instruction, vPos and texkill. */
static void test_sm3(IDirect3DDevice9 *dev, IDirect3DVertexDeclaration9 *decl) {
  static const DWORD vs[] = {
      D3DVS_VERSION(3, 0),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_POSITION, 0), T_DST(D3DSPR_INPUT, 0, T_ALL),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_POSITION, 0), T_DST(D3DSPR_OUTPUT, 0, T_ALL),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_COLOR, 0), T_DST(D3DSPR_OUTPUT, 1, T_ALL),
      I2(D3DSIO_DEFI, 5), T_DST(D3DSPR_CONSTINT, 0, T_ALL), 3, 0, 0, 0,
      I2(D3DSIO_DEF, 5), T_DST(D3DSPR_CONST, 10, T_ALL), 0, 0, 0, ONE,
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_OUTPUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_CONST, 10),
      I2(D3DSIO_REP, 1), T_SRC(D3DSPR_CONSTINT, 0),
      I2(D3DSIO_ADD, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0), T_SRC(D3DSPR_CONST, 4),
      I2(D3DSIO_ENDREP, 0),
      I2(D3DSIO_IF, 1), T_SRC(D3DSPR_CONSTBOOL, 0),
      I2(D3DSIO_ADD, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0), T_SRC(D3DSPR_CONST, 5),
      I2(D3DSIO_ENDIF, 0),
      I2(D3DSIO_CALL, 1), T_SRC(D3DSPR_LABEL, 0),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_OUTPUT, 1, T_ALL), T_SRC(D3DSPR_TEMP, 0),
      I2(D3DSIO_RET, 0),
      I2(D3DSIO_LABEL, 1), T_SRC(D3DSPR_LABEL, 0),
      I2(D3DSIO_MUL, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0), T_SRC(D3DSPR_CONST, 6),
      I2(D3DSIO_RET, 0),
      D3DSIO_END};
  /* r0 = v0 + c[1] + c[2] (loop aL from 1, 2 times); r1 = vPos - c3;
   * texkill r1.x; setp_gt p0.x, r1.x, 0; (p0.x) mov r0.y, 1. */
  static const DWORD ps[] = {
      D3DPS_VERSION(3, 0),
      I2(D3DSIO_DCL, 2), DCLU(D3DDECLUSAGE_COLOR, 0), T_DST(D3DSPR_INPUT, 0, T_ALL),
      I2(D3DSIO_DCL, 2), 0x80000000UL, T_DST(D3DSPR_MISCTYPE, 0, 3),
      I2(D3DSIO_DEFI, 5), T_DST(D3DSPR_CONSTINT, 0, T_ALL), 2, 1, 1, 0,
      I2(D3DSIO_DEF, 5), T_DST(D3DSPR_CONST, 9, T_ALL), 0, 0, 0, ONE,
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
      I2(D3DSIO_LOOP, 2), T_SRC(D3DSPR_LOOP, 0), T_SRC(D3DSPR_CONSTINT, 0),
      I2(D3DSIO_ADD, 4), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0),
      T_SRC(D3DSPR_CONST, 0) | D3DSHADER_ADDRMODE_RELATIVE, T_SRC(D3DSPR_LOOP, 0),
      I2(D3DSIO_ENDLOOP, 0),
      I2(D3DSIO_ADD, 3), T_DST(D3DSPR_TEMP, 1, T_ALL), T_SRC(D3DSPR_MISCTYPE, 0),
      T_SRC(D3DSPR_CONST, 3) | D3DSPSM_NEG,
      I2(D3DSIO_TEXKILL, 1), T_DST(D3DSPR_TEMP, 1, 1),
      I2(D3DSIO_SETP, 3) | (D3DSPC_GT << 16), T_DST(D3DSPR_PREDICATE, 0, 1),
      T_SRC(D3DSPR_TEMP, 1), T_SRC(D3DSPR_CONST, 9) & ~D3DSP_SWIZZLE_MASK,
      I2(D3DSIO_MOV, 3) | D3DSHADER_INSTRUCTION_PREDICATED, T_DST(D3DSPR_TEMP, 0, 2),
      T_SRC(D3DSPR_PREDICATE, 0) & ~D3DSP_SWIZZLE_MASK,
      (T_SRC(D3DSPR_CONST, 9) & ~D3DSP_SWIZZLE_MASK) | D3DSP_REPLICATEALPHA,
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0),
      D3DSIO_END};
  static const float vsc[12] = {0.2f, 0, 0, 0, 0, 0.5f, 0, 0, 1, 1, 1, 1}; /* c4 to c6 */
  static const float psc[16] = {9, 9, 9, 9, 0, 0, 0.25f, 0, 0, 0, 0.25f, 0, 40, 0, 0, 0};
  static const BOOL on = TRUE, off = FALSE;
  IDirect3DVertexShader9 *vsh = NULL;
  IDirect3DPixelShader9 *psh = NULL;
  CHECK(IDirect3DDevice9_CreateVertexShader(dev, vs, &vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps, &psh) == D3D_OK);
  if (!vsh || !psh)
    goto out;
  CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev, 4, vsc, 3) == D3D_OK);
  CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev, 0, psc, 4) == D3D_OK);
  CHECK(IDirect3DDevice9_SetVertexShader(dev, vsh) == D3D_OK);
  CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
  /* 3 times 0.2 red; c5 is off. The loop adds 0.25 blue twice. */
  CHECK(IDirect3DDevice9_SetVertexShaderConstantB(dev, 0, &off, 1) == D3D_OK);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0x123456, 1.0f, 0) == D3D_OK);
  draw_clip(dev, decl, -1.0f, 1.0f);
  /* x < 40 is killed. x > 40 has green from the predicate. */
  CHECK(back_pixel(dev, 20, 30) == 0x123456);
  CHECK(near_color(back_pixel(dev, 50, 30), 0x99FF80));
  CHECK(IDirect3DDevice9_SetVertexShaderConstantB(dev, 0, &on, 1) == D3D_OK);
  draw_clip(dev, decl, -1.0f, 1.0f);
  CHECK(near_color(back_pixel(dev, 50, 30), 0x99FF80));
  /* With a ps_2_0 that shows the vertex color, c5 adds 0.5 green. */
  {
    static const DWORD ps2[] = {
        D3DPS_VERSION(2, 0),
        I2(D3DSIO_DCL, 2), 0x80000000UL, T_DST(D3DSPR_INPUT, 0, T_ALL),
        I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 0, T_ALL), T_SRC(D3DSPR_INPUT, 0),
        D3DSIO_END};
    IDirect3DPixelShader9 *p2 = NULL;
    CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps2, &p2) == D3D_OK);
    if (p2) {
      CHECK(IDirect3DDevice9_SetPixelShader(dev, p2) == D3D_OK);
      draw_clip(dev, decl, -1.0f, 1.0f);
      CHECK(near_color(back_pixel(dev, 20, 30), 0x998000));
      CHECK(IDirect3DDevice9_SetVertexShaderConstantB(dev, 0, &off, 1) == D3D_OK);
      draw_clip(dev, decl, -1.0f, 1.0f);
      CHECK(near_color(back_pixel(dev, 20, 30), 0x990000));
      CHECK(IDirect3DDevice9_SetPixelShader(dev, NULL) == D3D_OK);
      IDirect3DPixelShader9_Release(p2);
    }
  }
out:
  IDirect3DDevice9_SetPixelShader(dev, NULL);
  IDirect3DDevice9_SetVertexShader(dev, NULL);
  if (vsh)
    IDirect3DVertexShader9_Release(vsh);
  if (psh)
    IDirect3DPixelShader9_Release(psh);
}

/* Draws a quad of the whole render target with the texture of stage 0. */
static void draw_tex_quad(IDirect3DDevice9 *dev) {
  tex_vertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? (float)RT : 0.0f;
    v[i].y = i & 2 ? (float)RT : 0.0f;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].u = i & 1 ? 1.0f : 0.0f;
    v[i].v = i & 2 ? 1.0f : 0.0f;
  }
  CHECK(IDirect3DDevice9_SetFVF(dev, TEX_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
}

/* Tests the sRGB reads (D3DSAMP_SRGBTEXTURE) and writes
 * (D3DRS_SRGBWRITEENABLE). */
static void test_srgb(IDirect3D9 *d3d, IDirect3DDevice9 *dev) {
  IDirect3DTexture9 *t = NULL;
  D3DLOCKED_RECT lr;
  int i;
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                     D3DUSAGE_QUERY_SRGBREAD, D3DRTYPE_TEXTURE,
                                     D3DFMT_A8R8G8B8) == D3D_OK);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                     D3DUSAGE_QUERY_SRGBREAD, D3DRTYPE_TEXTURE,
                                     D3DFMT_DXT1) == D3D_OK);
  CHECK(IDirect3D9_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
                                     D3DUSAGE_QUERY_SRGBWRITE, D3DRTYPE_TEXTURE,
                                     D3DFMT_R5G6B5) == D3DERR_NOTAVAILABLE);
  CHECK(IDirect3DDevice9_CreateTexture(dev, 2, 2, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &t,
                                       NULL) == D3D_OK);
  if (!t)
    return;
  CHECK(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (i = 0; i < 2; i++)
    ((DWORD *)(void *)((BYTE *)lr.pBits + i * lr.Pitch))[0] =
        ((DWORD *)(void *)((BYTE *)lr.pBits + i * lr.Pitch))[1] = 0x808080;
  IDirect3DTexture9_UnlockRect(t, 0);
  CHECK(IDirect3DDevice9_SetTexture(dev, 0, (IDirect3DBaseTexture9 *)t) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) ==
        D3D_OK);
  /* sRGB 0x80 is 0.216 linear (0x37). */
  draw_tex_quad(dev);
  CHECK(back_pixel(dev, 30, 30) == 0x808080);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_SRGBTEXTURE, TRUE) == D3D_OK);
  draw_tex_quad(dev);
  CHECK(near_color(back_pixel(dev, 30, 30), 0x373737));
  /* The write changes the linear value back to sRGB. */
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_SRGBWRITEENABLE, TRUE) == D3D_OK);
  draw_tex_quad(dev);
  CHECK(near_color(back_pixel(dev, 30, 30), 0x808080));
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_SRGBWRITEENABLE, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_SRGBTEXTURE, FALSE) == D3D_OK);
  draw_tex_quad(dev);
  CHECK(back_pixel(dev, 30, 30) == 0x808080);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) == D3D_OK);
  IDirect3DDevice9_SetTexture(dev, 0, NULL);
  IDirect3DTexture9_Release(t);
}

/* Makes a 1 x 1 texture of the color c. */
static IDirect3DTexture9 *color_texture(IDirect3DDevice9 *dev, DWORD c) {
  IDirect3DTexture9 *t = NULL;
  D3DLOCKED_RECT lr;
  CHECK(IDirect3DDevice9_CreateTexture(dev, 1, 1, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &t,
                                       NULL) == D3D_OK);
  if (t && SUCCEEDED(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0))) {
    *(DWORD *)lr.pBits = c;
    IDirect3DTexture9_UnlockRect(t, 0);
  }
  return t;
}

/* Tests a pixel shader that reads the samplers 2 and 9: they get the
 * texture units 0 and 1. A shader that reads 9 samplers is refused. */
static void test_sampler_units(IDirect3DDevice9 *dev) {
  static const DWORD ps[] = {
      D3DPS_VERSION(2, 0),
      I2(D3DSIO_DCL, 2), 0x80000000UL, T_DST(D3DSPR_TEXTURE, 0, T_ALL),
      I2(D3DSIO_DCL, 2), DCL2D, T_DST(D3DSPR_SAMPLER, 2, T_ALL),
      I2(D3DSIO_DCL, 2), DCL2D, T_DST(D3DSPR_SAMPLER, 9, T_ALL),
      I2(D3DSIO_TEX, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEXTURE, 0),
      T_SRC(D3DSPR_SAMPLER, 2),
      I2(D3DSIO_TEX, 3), T_DST(D3DSPR_TEMP, 1, T_ALL), T_SRC(D3DSPR_TEXTURE, 0),
      T_SRC(D3DSPR_SAMPLER, 9),
      I2(D3DSIO_ADD, 3), T_DST(D3DSPR_TEMP, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0), T_SRC(D3DSPR_TEMP, 1),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 0, T_ALL), T_SRC(D3DSPR_TEMP, 0),
      D3DSIO_END};
  DWORD many[48];
  IDirect3DPixelShader9 *psh = NULL, *bad = NULL;
  IDirect3DTexture9 *red = color_texture(dev, 0xFF0000), *blue = color_texture(dev, 0x0000FF);
  IDirect3DTexture9 *green = color_texture(dev, 0x00FF00);
  UINT n = 0, i;
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps, &psh) == D3D_OK);
  if (psh && red && blue && green) {
    CHECK(IDirect3DDevice9_SetTexture(dev, 2, (IDirect3DBaseTexture9 *)red) == D3D_OK);
    CHECK(IDirect3DDevice9_SetTexture(dev, 9, (IDirect3DBaseTexture9 *)blue) == D3D_OK);
    /* Unit 0 and unit 1 have other textures for the fixed function. */
    CHECK(IDirect3DDevice9_SetTexture(dev, 0, (IDirect3DBaseTexture9 *)green) == D3D_OK);
    CHECK(IDirect3DDevice9_SetTexture(dev, 1, (IDirect3DBaseTexture9 *)green) == D3D_OK);
    CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
    draw_tex_quad(dev);
    CHECK(back_pixel(dev, 30, 30) == 0xFF00FF);
    /* The fixed function pipeline reads stage 0 again. */
    CHECK(IDirect3DDevice9_SetPixelShader(dev, NULL) == D3D_OK);
    CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) ==
          D3D_OK);
    draw_tex_quad(dev);
    CHECK(back_pixel(dev, 30, 30) == 0x00FF00);
    CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) ==
          D3D_OK);
  }
  /* 9 samplers do not fit in the 8 units. */
  many[n++] = D3DPS_VERSION(2, 0);
  for (i = 0; i < 9; i++) {
    many[n++] = I2(D3DSIO_DCL, 2);
    many[n++] = DCL2D;
    many[n++] = T_DST(D3DSPR_SAMPLER, i + 3, T_ALL);
  }
  many[n++] = I2(D3DSIO_DCL, 2);
  many[n++] = 0x80000000UL;
  many[n++] = T_DST(D3DSPR_TEXTURE, 0, T_ALL);
  many[n++] = I2(D3DSIO_TEX, 3);
  many[n++] = T_DST(D3DSPR_TEMP, 0, T_ALL);
  many[n++] = T_SRC(D3DSPR_TEXTURE, 0);
  many[n++] = T_SRC(D3DSPR_SAMPLER, 3);
  many[n++] = I2(D3DSIO_MOV, 2);
  many[n++] = T_DST(D3DSPR_COLOROUT, 0, T_ALL);
  many[n++] = T_SRC(D3DSPR_TEMP, 0);
  many[n++] = D3DSIO_END;
  CHECK(n <= sizeof(many) / sizeof(many[0]));
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, many, &bad) == D3DERR_INVALIDCALL);
  for (i = 0; i < 10; i++)
    IDirect3DDevice9_SetTexture(dev, i, NULL);
  if (psh)
    IDirect3DPixelShader9_Release(psh);
  if (red)
    IDirect3DTexture9_Release(red);
  if (blue)
    IDirect3DTexture9_Release(blue);
  if (green)
    IDirect3DTexture9_Release(green);
}

/* Gives the pixel (x, y) of the render target s of 32 x 32 pixels,
 * through a copy in system memory, as 0xRRGGBB. */
static DWORD rt_pixel(IDirect3DDevice9 *dev, IDirect3DSurface9 *s, D3DFORMAT fmt, int x, int y) {
  IDirect3DSurface9 *sys = NULL;
  D3DLOCKED_RECT lr;
  DWORD v = 0xDEADBEEF;
  if (FAILED(IDirect3DDevice9_CreateOffscreenPlainSurface(dev, 32, 32, fmt, D3DPOOL_SYSTEMMEM,
                                                         &sys, NULL)))
    return v;
  if (SUCCEEDED(IDirect3DDevice9_GetRenderTargetData(dev, s, sys)) &&
      SUCCEEDED(IDirect3DSurface9_LockRect(sys, &lr, NULL, D3DLOCK_READONLY))) {
    const BYTE *row = (const BYTE *)lr.pBits + y * lr.Pitch;
    if (fmt == D3DFMT_R5G6B5) {
      WORD p = ((const WORD *)(const void *)row)[x];
      v = ((DWORD)(p >> 11) << 19) | ((DWORD)((p >> 5) & 63) << 10) | ((DWORD)(p & 31) << 3);
    } else {
      v = ((const DWORD *)(const void *)row)[x] & 0xFFFFFF;
    }
    IDirect3DSurface9_UnlockRect(sys);
  }
  IDirect3DSurface9_Release(sys);
  return v;
}

/* Tests multiple render targets: a ps_3_0 shader writes oC0 to a 32-bit
 * target and oC1 to a 16-bit target. Clear clears both. */
static void test_mrt(IDirect3DDevice9 *dev) {
  static const DWORD ps[] = {
      D3DPS_VERSION(3, 0),
      I2(D3DSIO_DEF, 5), T_DST(D3DSPR_CONST, 0, T_ALL), ONE, 0, 0, ONE,
      I2(D3DSIO_DEF, 5), T_DST(D3DSPR_CONST, 1, T_ALL), 0, ONE, 0, ONE,
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 0, T_ALL), T_SRC(D3DSPR_CONST, 0),
      I2(D3DSIO_MOV, 2), T_DST(D3DSPR_COLOROUT, 1, T_ALL), T_SRC(D3DSPR_CONST, 1),
      D3DSIO_END};
  IDirect3DSurface9 *a = NULL, *b = NULL, *old = NULL, *got = NULL;
  IDirect3DPixelShader9 *psh = NULL;
  tl_vertex v[4];
  CHECK(IDirect3DDevice9_CreateRenderTarget(dev, 32, 32, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0,
                                            FALSE, &a, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateRenderTarget(dev, 32, 32, D3DFMT_R5G6B5, D3DMULTISAMPLE_NONE, 0,
                                            FALSE, &b, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreatePixelShader(dev, ps, &psh) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 0, &old) == D3D_OK);
  if (!a || !b || !psh || !old)
    goto out;
  CHECK(IDirect3DDevice9_SetRenderTarget(dev, 0, a) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderTarget(dev, 1, b) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 1, &got) == D3D_OK && got == b);
  if (got)
    IDirect3DSurface9_Release(got);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0x0000FF, 1.0f, 0) == D3D_OK);
  CHECK(rt_pixel(dev, b, D3DFMT_R5G6B5, 30, 30) == 0x0000F8);
  quad(v, 0, 0, 16, 16, 0xFFFFFF);
  CHECK(IDirect3DDevice9_SetPixelShader(dev, psh) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(rt_pixel(dev, a, D3DFMT_X8R8G8B8, 4, 4) == 0xFF0000);
  CHECK(rt_pixel(dev, b, D3DFMT_R5G6B5, 4, 4) == 0x00FC00);
  CHECK(rt_pixel(dev, a, D3DFMT_X8R8G8B8, 30, 30) == 0x0000FF);
  /* Without render target 1, b keeps its pixels. */
  CHECK(IDirect3DDevice9_SetRenderTarget(dev, 1, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(rt_pixel(dev, b, D3DFMT_R5G6B5, 4, 4) == 0x00FC00);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 1, &got) == D3DERR_NOTFOUND);
out:
  IDirect3DDevice9_SetPixelShader(dev, NULL);
  IDirect3DDevice9_SetRenderTarget(dev, 1, NULL);
  if (old) {
    IDirect3DDevice9_SetRenderTarget(dev, 0, old);
    IDirect3DSurface9_Release(old);
  }
  if (psh)
    IDirect3DPixelShader9_Release(psh);
  if (a)
    IDirect3DSurface9_Release(a);
  if (b)
    IDirect3DSurface9_Release(b);
}

/* Tests the shaders of shader model 2 and 3. */
static void test_shader_models(IDirect3DDevice9 *dev) {
  static const D3DVERTEXELEMENT9 elems[] = {
      {0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
      {0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
      D3DDECL_END()};
  IDirect3DVertexDeclaration9 *decl = NULL;
  CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev, elems, &decl) == D3D_OK);
  if (!decl)
    return;
  test_sm2(dev, decl);
  test_sm3(dev, decl);
  test_sampler_units(dev);
  test_mrt(dev);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  IDirect3DVertexDeclaration9_Release(decl);
}

/* Tests textures with the sampler states and the stage constant. */
static void test_textures(IDirect3DDevice9 *dev) {
  IDirect3DTexture9 *t = NULL;
  IDirect3DSurface9 *lvl = NULL;
  D3DSURFACE_DESC sd;
  D3DLOCKED_RECT lr;
  tex_vertex v[4];
  DWORD val = 0;
  int i, x, y;
  CHECK(IDirect3DDevice9_GetSamplerState(dev, 0, D3DSAMP_ADDRESSU, &val) == D3D_OK);
  CHECK(val == D3DTADDRESS_WRAP);
  CHECK(IDirect3DDevice9_GetSamplerState(dev, 0, D3DSAMP_MAXANISOTROPY, &val) == D3D_OK);
  CHECK(val == 1);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, D3DVERTEXTEXTURESAMPLER0, D3DSAMP_MINFILTER,
                                         D3DTEXF_POINT) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateTexture(dev, 4, 4, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t,
                                       NULL) == D3D_OK);
  if (!t)
    return;
  CHECK(IDirect3DTexture9_GetLevelCount(t) == 3);
  CHECK(IDirect3DTexture9_GetLevelDesc(t, 0, &sd) == D3D_OK && sd.Width == 4);
  CHECK(IDirect3DTexture9_GetSurfaceLevel(t, 0, &lvl) == D3D_OK);
  if (lvl)
    IDirect3DSurface9_Release(lvl);
  CHECK(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (y = 0; y < 4; y++)
    for (x = 0; x < 4; x++)
      ((DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = 0xFF0080FF;
  CHECK(IDirect3DTexture9_UnlockRect(t, 0) == D3D_OK);
  for (i = 0; i < 4; i++) {
    v[i].x = i & 1 ? (float)RT : 0.0f;
    v[i].y = i & 2 ? (float)RT : 0.0f;
    v[i].z = 0.5f;
    v[i].rhw = 1.0f;
    v[i].u = i & 1 ? 1.0f : 0.0f;
    v[i].v = i & 2 ? 1.0f : 0.0f;
  }
  CHECK(IDirect3DDevice9_SetTexture(dev, 0, (IDirect3DBaseTexture9 *)t) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1) ==
        D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TEX_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0x0080FF);
  /* D3DTA_CONSTANT selects the constant of the stage. */
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_CONSTANT, 0xFF204060) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_CONSTANT) ==
        D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(near_color(back_pixel(dev, 30, 30), 0x204060));
  CHECK(IDirect3DDevice9_SetTexture(dev, 0, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DTexture9_Release(t) == 0);
}

/* Tests an autogen mipmap texture: the program sees one level and the
 * device makes the others. */
static void test_autogen(IDirect3DDevice9 *dev) {
  IDirect3DTexture9 *t = NULL;
  D3DLOCKED_RECT lr;
  int x, y;
  CHECK(IDirect3DDevice9_CreateTexture(dev, 8, 8, 0, D3DUSAGE_AUTOGENMIPMAP, D3DFMT_X8R8G8B8,
                                       D3DPOOL_MANAGED, &t, NULL) == D3D_OK);
  if (!t)
    return;
  CHECK(IDirect3DTexture9_GetLevelCount(t) == 1);
  CHECK(IDirect3DTexture9_GetAutoGenFilterType(t) == D3DTEXF_LINEAR);
  CHECK(IDirect3DTexture9_SetAutoGenFilterType(t, D3DTEXF_POINT) == D3D_OK);
  CHECK(IDirect3DTexture9_GetAutoGenFilterType(t) == D3DTEXF_POINT);
  CHECK(IDirect3DTexture9_SetAutoGenFilterType(t, D3DTEXF_NONE) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0) == D3D_OK);
  for (y = 0; y < 8; y++)
    for (x = 0; x < 8; x++)
      ((DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = 0x00FF00;
  CHECK(IDirect3DTexture9_UnlockRect(t, 0) == D3D_OK);
  IDirect3DTexture9_GenerateMipSubLevels(t);
  CHECK(IDirect3DTexture9_LockRect(t, 1, &lr, NULL, 0) == D3DERR_INVALIDCALL);
  CHECK(IDirect3DTexture9_Release(t) == 0);
}

/* Tests the scissor rectangle, the two-sided stencil and the depth
 * bias. */
static void test_raster(IDirect3DDevice9 *dev) {
  RECT r = {8, 8, 24, 24}, got;
  D3DVIEWPORT9 vp = {0, 0, RT, RT, 0.0f, 1.0f};
  IDirect3DSurface9 *bb = NULL;
  tl_vertex v[4];
  quad(v, 0, 0, RT, RT, 0xFFFFFF);
  CHECK(IDirect3DDevice9_GetScissorRect(dev, &got) == D3D_OK);
  CHECK(got.right == RT && got.bottom == RT);
  CHECK(IDirect3DDevice9_SetScissorRect(dev, &r) == D3D_OK);
  CHECK(IDirect3DDevice9_GetScissorRect(dev, &got) == D3D_OK && got.left == 8);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_SCISSORTESTENABLE, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(back_pixel(dev, 10, 10) == 0xFFFFFF);
  CHECK(back_pixel(dev, 30, 30) == 0x000000);
  /* The clear obeys the scissor rectangle too. */
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0xFF0000, 1.0f, 0) == D3D_OK);
  CHECK(back_pixel(dev, 10, 10) == 0xFF0000);
  CHECK(back_pixel(dev, 2, 2) == 0x000000);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_SCISSORTESTENABLE, FALSE) == D3D_OK);
  /* SetViewport keeps the scissor rectangle. SetRenderTarget resets it. */
  CHECK(IDirect3DDevice9_SetViewport(dev, &vp) == D3D_OK);
  CHECK(IDirect3DDevice9_GetScissorRect(dev, &got) == D3D_OK && got.left == 8);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 0, &bb) == D3D_OK);
  if (bb) {
    CHECK(IDirect3DDevice9_SetRenderTarget(dev, 0, bb) == D3D_OK);
    CHECK(IDirect3DDevice9_GetScissorRect(dev, &got) == D3D_OK && got.left == 0);
    IDirect3DSurface9_Release(bb);
  }

  /* The quad is clockwise: a CCW stencil function of NEVER does not
   * apply to it. */
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_CULLMODE, D3DCULL_NONE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_STENCILENABLE, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_TWOSIDEDSTENCILMODE, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_STENCILFUNC, D3DCMP_ALWAYS) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_CCW_STENCILFUNC, D3DCMP_NEVER) == D3D_OK);
  draw_tl(dev, v);
  CHECK(back_pixel(dev, 30, 30) == 0xFFFFFF);
  /* The reversed winding uses the CCW function. */
  {
    tl_vertex w[4];
    w[0] = v[1];
    w[1] = v[0];
    w[2] = v[3];
    w[3] = v[2];
    draw_tl(dev, w);
    CHECK(back_pixel(dev, 30, 30) == 0x000000);
  }
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_TWOSIDEDSTENCILMODE, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_STENCILENABLE, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_CULLMODE, D3DCULL_CCW) == D3D_OK);

  /* A depth bias pushes the second quad of the same depth behind. */
  {
    float bias = 0.1f;
    DWORD dw;
    memcpy(&dw, &bias, sizeof(dw));
    CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE) == D3D_OK);
    quad(v, 0, 0, RT, RT, 0x00FF00);
    draw_tl(dev, v);
    CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_DEPTHBIAS, dw) == D3D_OK);
    quad(v, 0, 0, RT, RT, 0x0000FF);
    CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) ==
          D3D_OK);
    CHECK(back_pixel(dev, 30, 30) == 0x00FF00);
    CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_DEPTHBIAS, 0) == D3D_OK);
    CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_FALSE) == D3D_OK);
  }
}

/* Tests the queries. */
static void test_queries(IDirect3DDevice9 *dev) {
  IDirect3DQuery9 *q = NULL;
  DWORD samples = 0;
  BOOL done = FALSE;
  UINT64 freq = 0;
  tl_vertex v[4];
  CHECK(IDirect3DDevice9_CreateQuery(dev, D3DQUERYTYPE_OCCLUSION, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateQuery(dev, D3DQUERYTYPE_VERTEXTIMINGS, NULL) ==
        D3DERR_NOTAVAILABLE);
  CHECK(IDirect3DDevice9_CreateQuery(dev, D3DQUERYTYPE_OCCLUSION, &q) == D3D_OK);
  if (q) {
    CHECK(IDirect3DQuery9_GetType(q) == D3DQUERYTYPE_OCCLUSION);
    CHECK(IDirect3DQuery9_GetDataSize(q) == sizeof(DWORD));
    CHECK(IDirect3DQuery9_Issue(q, D3DISSUE_BEGIN) == D3D_OK);
    quad(v, 0, 0, 16, 8, 0xFFFFFF);
    draw_tl(dev, v);
    CHECK(IDirect3DQuery9_Issue(q, D3DISSUE_END) == D3D_OK);
    CHECK(IDirect3DQuery9_GetData(q, &samples, sizeof(samples), D3DGETDATA_FLUSH) == S_OK);
    CHECK(samples == 128);
    CHECK(IDirect3DQuery9_Release(q) == 0);
  }
  CHECK(IDirect3DDevice9_CreateQuery(dev, D3DQUERYTYPE_EVENT, &q) == D3D_OK);
  if (q) {
    CHECK(IDirect3DQuery9_Issue(q, D3DISSUE_END) == D3D_OK);
    CHECK(IDirect3DQuery9_GetData(q, &done, sizeof(done), D3DGETDATA_FLUSH) == S_OK && done);
    CHECK(IDirect3DQuery9_Release(q) == 0);
  }
  CHECK(IDirect3DDevice9_CreateQuery(dev, D3DQUERYTYPE_TIMESTAMPFREQ, &q) == D3D_OK);
  if (q) {
    CHECK(IDirect3DQuery9_Issue(q, D3DISSUE_END) == D3D_OK);
    CHECK(IDirect3DQuery9_GetData(q, &freq, sizeof(freq), 0) == S_OK && freq > 0);
    CHECK(IDirect3DQuery9_Release(q) == 0);
  }
}

/* Tests render target textures, StretchRect, ColorFill, UpdateSurface
 * and GetRenderTargetData. */
static void test_surfaces(IDirect3DDevice9 *dev) {
  IDirect3DTexture9 *t = NULL;
  IDirect3DSurface9 *lvl = NULL, *old = NULL, *sys = NULL, *off = NULL, *rt = NULL, *rt1 = NULL;
  RECT half = {0, 0, 16, 32};
  tl_vertex v[4];
  CHECK(IDirect3DDevice9_CreateTexture(dev, 32, 32, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8,
                                       D3DPOOL_DEFAULT, &t, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(dev, 32, 32, D3DFMT_X8R8G8B8,
                                                     D3DPOOL_SYSTEMMEM, &sys, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(dev, 32, 32, D3DFMT_X8R8G8B8,
                                                     D3DPOOL_DEFAULT, &off, NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateRenderTarget(dev, 32, 32, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0,
                                            TRUE, &rt, NULL) == D3D_OK);
  if (!t || !sys || !off || !rt)
    goto out;
  IDirect3DTexture9_GetSurfaceLevel(t, 0, &lvl);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 0, &old) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 1, &rt1) == D3DERR_NOTFOUND && !rt1);
  CHECK(IDirect3DDevice9_GetRenderTarget(dev, 4, &rt1) == D3DERR_INVALIDCALL && !rt1);
  CHECK(IDirect3DDevice9_SetRenderTarget(dev, 0, lvl) == D3D_OK);
  quad(v, 0, 0, 16, 16, 0xFF00FF);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0x404040, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TL_FVF) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0])) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderTargetData(dev, lvl, sys) == D3D_OK);
  CHECK(pixel(sys, 4, 4) == 0xFF00FF);
  CHECK(pixel(sys, 20, 20) == 0x404040);
  CHECK(IDirect3DDevice9_SetRenderTarget(dev, 0, old) == D3D_OK);
  /* ColorFill, then UpdateSurface from system memory. */
  CHECK(IDirect3DDevice9_ColorFill(dev, off, NULL, 0x123456) == D3D_OK);
  CHECK(pixel(off, 5, 5) == 0x123456);
  CHECK(IDirect3DDevice9_UpdateSurface(dev, sys, &half, off, NULL) == D3D_OK);
  CHECK(pixel(off, 4, 4) == 0xFF00FF);
  CHECK(pixel(off, 20, 20) == 0x123456);
  /* StretchRect scales the texture level into the back buffer. */
  CHECK(IDirect3DDevice9_StretchRect(dev, lvl, NULL, old, NULL, D3DTEXF_POINT) == D3D_OK);
  CHECK(back_pixel(dev, 10, 10) == 0xFF00FF);
  CHECK(back_pixel(dev, 50, 50) == 0x404040);
out:
  if (old)
    IDirect3DSurface9_Release(old);
  if (lvl)
    IDirect3DSurface9_Release(lvl);
  if (rt)
    IDirect3DSurface9_Release(rt);
  if (off)
    IDirect3DSurface9_Release(off);
  if (sys)
    IDirect3DSurface9_Release(sys);
  if (t)
    IDirect3DTexture9_Release(t);
}

/* Tests the state blocks: a recorded block and a block of all the
 * states. */
static void test_state_blocks(IDirect3DDevice9 *dev) {
  IDirect3DStateBlock9 *sb = NULL, *all = NULL;
  IDirect3DDevice9 *owner = NULL;
  DWORD v = 0;
  float c[4] = {1, 2, 3, 4}, r[4];
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_FOGENABLE, FALSE) == D3D_OK);
  CHECK(IDirect3DDevice9_BeginStateBlock(dev) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_FOGENABLE, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP) == D3D_OK);
  CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev, 5, c, 1) == D3D_OK);
  CHECK(IDirect3DDevice9_EndStateBlock(dev, &sb) == D3D_OK);
  if (!sb)
    return;
  /* Recording does not change the device. */
  CHECK(IDirect3DDevice9_GetRenderState(dev, D3DRS_FOGENABLE, &v) == D3D_OK && v == FALSE);
  CHECK(IDirect3DDevice9_GetSamplerState(dev, 1, D3DSAMP_ADDRESSU, &v) == D3D_OK);
  CHECK(v == D3DTADDRESS_WRAP);
  CHECK(IDirect3DStateBlock9_GetDevice(sb, &owner) == D3D_OK && owner == dev);
  if (owner)
    IDirect3DDevice9_Release(owner);
  CHECK(IDirect3DStateBlock9_Apply(sb) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderState(dev, D3DRS_FOGENABLE, &v) == D3D_OK && v == TRUE);
  CHECK(IDirect3DDevice9_GetSamplerState(dev, 1, D3DSAMP_ADDRESSU, &v) == D3D_OK);
  CHECK(v == D3DTADDRESS_CLAMP);
  CHECK(IDirect3DDevice9_GetVertexShaderConstantF(dev, 5, r, 1) == D3D_OK && r[2] == 3.0f);
  /* Capture takes the current values of the recorded states only. */
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_FOGENABLE, FALSE) == D3D_OK);
  CHECK(IDirect3DStateBlock9_Capture(sb) == D3D_OK);
  CHECK(IDirect3DDevice9_SetRenderState(dev, D3DRS_FOGENABLE, TRUE) == D3D_OK);
  CHECK(IDirect3DStateBlock9_Apply(sb) == D3D_OK);
  CHECK(IDirect3DDevice9_GetRenderState(dev, D3DRS_FOGENABLE, &v) == D3D_OK && v == FALSE);
  CHECK(IDirect3DStateBlock9_Release(sb) == 0);
  /* A block of all the states. */
  CHECK(IDirect3DDevice9_CreateStateBlock(dev, D3DSBT_ALL, &all) == D3D_OK);
  if (!all)
    return;
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 1, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP) == D3D_OK);
  CHECK(IDirect3DDevice9_SetFVF(dev, TEX_FVF) == D3D_OK);
  CHECK(IDirect3DStateBlock9_Apply(all) == D3D_OK);
  CHECK(IDirect3DDevice9_GetSamplerState(dev, 1, D3DSAMP_ADDRESSU, &v) == D3D_OK);
  CHECK(v == D3DTADDRESS_CLAMP);
  CHECK(IDirect3DDevice9_GetFVF(dev, &v) == D3D_OK && v == TL_FVF);
  CHECK(IDirect3DStateBlock9_Release(all) == 0);
  CHECK(IDirect3DDevice9_SetSamplerState(dev, 1, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP) == D3D_OK);
}

/* Tests instanced draws: stream 1 holds one color for each instance. */
static void test_instancing(IDirect3DDevice9 *dev) {
  static const D3DVERTEXELEMENT9 elems[] = {
      {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITIONT, 0},
      {1, 0, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
      D3DDECL_END()};
  static const WORD idx[6] = {0, 1, 2, 2, 1, 3};
  IDirect3DVertexDeclaration9 *decl = NULL;
  IDirect3DVertexBuffer9 *geo = NULL, *inst = NULL;
  IDirect3DIndexBuffer9 *ib = NULL;
  UINT freq = 0;
  float pos[16];
  DWORD col[2] = {0xFFFF0000, 0xFF0000FF};
  void *p;
  int i;
  /* One quad. Each instance draws it in its own color over the last. */
  for (i = 0; i < 4; i++) {
    pos[i * 4 + 0] = i & 1 ? (float)RT : 0.0f;
    pos[i * 4 + 1] = i & 2 ? (float)RT : 0.0f;
    pos[i * 4 + 2] = 0.5f;
    pos[i * 4 + 3] = 1.0f;
  }
  CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev, elems, &decl) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateVertexBuffer(dev, 64, 0, 0, D3DPOOL_SYSTEMMEM, &geo, NULL) ==
        D3D_OK);
  CHECK(IDirect3DDevice9_CreateVertexBuffer(dev, sizeof(col), 0, 0, D3DPOOL_SYSTEMMEM, &inst,
                                            NULL) == D3D_OK);
  CHECK(IDirect3DDevice9_CreateIndexBuffer(dev, sizeof(idx), 0, D3DFMT_INDEX16, D3DPOOL_SYSTEMMEM,
                                           &ib, NULL) == D3D_OK);
  if (!decl || !geo || !inst || !ib)
    goto out;
  IDirect3DVertexBuffer9_Lock(geo, 0, 0, &p, 0);
  memcpy(p, pos, 64);
  IDirect3DVertexBuffer9_Unlock(geo);
  IDirect3DVertexBuffer9_Lock(inst, 0, 0, &p, 0);
  memcpy(p, col, sizeof(col));
  IDirect3DVertexBuffer9_Unlock(inst);
  IDirect3DIndexBuffer9_Lock(ib, 0, 0, &p, 0);
  memcpy(p, idx, sizeof(idx));
  IDirect3DIndexBuffer9_Unlock(ib);
  CHECK(IDirect3DDevice9_SetVertexDeclaration(dev, decl) == D3D_OK);
  CHECK(IDirect3DDevice9_SetStreamSource(dev, 0, geo, 0, 16) == D3D_OK);
  CHECK(IDirect3DDevice9_SetStreamSource(dev, 1, inst, 0, 4) == D3D_OK);
  CHECK(IDirect3DDevice9_SetIndices(dev, ib) == D3D_OK);
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 1, D3DSTREAMSOURCE_INSTANCEDATA | 1) == D3D_OK);
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 0, D3DSTREAMSOURCE_INDEXEDDATA | 2) == D3D_OK);
  CHECK(IDirect3DDevice9_GetStreamSourceFreq(dev, 0, &freq) == D3D_OK);
  CHECK(freq == (D3DSTREAMSOURCE_INDEXEDDATA | 2));
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 0, D3DSTREAMSOURCE_INSTANCEDATA |
                                                         D3DSTREAMSOURCE_INDEXEDDATA) ==
        D3DERR_INVALIDCALL);
  CHECK(IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2) == D3D_OK);
  /* The last instance is blue. */
  CHECK(back_pixel(dev, 30, 30) == 0x0000FF);
  /* One instance draws red. */
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 0, D3DSTREAMSOURCE_INDEXEDDATA | 1) == D3D_OK);
  CHECK(IDirect3DDevice9_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2) == D3D_OK);
  CHECK(back_pixel(dev, 30, 30) == 0xFF0000);
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 0, 1) == D3D_OK);
  CHECK(IDirect3DDevice9_SetStreamSourceFreq(dev, 1, 1) == D3D_OK);
out:
  IDirect3DDevice9_SetStreamSource(dev, 0, NULL, 0, 0);
  IDirect3DDevice9_SetStreamSource(dev, 1, NULL, 0, 0);
  IDirect3DDevice9_SetIndices(dev, NULL);
  IDirect3DDevice9_SetFVF(dev, TL_FVF);
  if (decl)
    IDirect3DVertexDeclaration9_Release(decl);
  if (geo)
    IDirect3DVertexBuffer9_Release(geo);
  if (inst)
    IDirect3DVertexBuffer9_Release(inst);
  if (ib)
    IDirect3DIndexBuffer9_Release(ib);
}

/* Tests lights, materials, clip planes and private data. */
static void test_misc(IDirect3DDevice9 *dev) {
  static const GUID tag = {0x12345678, 1, 2, {3, 4, 5, 6, 7, 8, 9, 10}};
  D3DLIGHT9 l, lg;
  D3DMATERIAL9 m, mg;
  float plane[4] = {1, 0, 0, 0}, pg[4];
  BOOL on = FALSE;
  IDirect3DSurface9 *s = NULL;
  IDirect3D9 *d3d = NULL;
  HDC dc = NULL;
  DWORD val = 42, got = 0, size = sizeof(got);
  memset(&l, 0, sizeof(l));
  l.Type = D3DLIGHT_DIRECTIONAL;
  l.Diffuse.r = 1.0f;
  l.Direction.z = 1.0f;
  CHECK(IDirect3DDevice9_SetLight(dev, 3, &l) == D3D_OK);
  CHECK(IDirect3DDevice9_GetLight(dev, 3, &lg) == D3D_OK && lg.Diffuse.r == 1.0f);
  CHECK(IDirect3DDevice9_LightEnable(dev, 3, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_GetLightEnable(dev, 3, &on) == D3D_OK && on);
  CHECK(IDirect3DDevice9_LightEnable(dev, 3, FALSE) == D3D_OK);
  memset(&m, 0, sizeof(m));
  m.Power = 5.0f;
  CHECK(IDirect3DDevice9_SetMaterial(dev, &m) == D3D_OK);
  CHECK(IDirect3DDevice9_GetMaterial(dev, &mg) == D3D_OK && mg.Power == 5.0f);
  CHECK(IDirect3DDevice9_SetClipPlane(dev, 0, plane) == D3D_OK);
  CHECK(IDirect3DDevice9_GetClipPlane(dev, 0, pg) == D3D_OK && pg[0] == 1.0f);
  CHECK(IDirect3DDevice9_GetDirect3D(dev, &d3d) == D3D_OK);
  if (d3d)
    IDirect3D9_Release(d3d);
  CHECK(IDirect3DDevice9_SetSoftwareVertexProcessing(dev, TRUE) == D3D_OK);
  CHECK(IDirect3DDevice9_GetSoftwareVertexProcessing(dev) == TRUE);
  CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(dev, 4, 4, D3DFMT_R5G6B5, D3DPOOL_SYSTEMMEM,
                                                     &s, NULL) == D3D_OK);
  if (s) {
    CHECK(IDirect3DSurface9_SetPrivateData(s, &tag, &val, sizeof(val), 0) == D3D_OK);
    CHECK(IDirect3DSurface9_GetPrivateData(s, &tag, &got, &size) == D3D_OK && got == 42);
    CHECK(IDirect3DSurface9_FreePrivateData(s, &tag) == D3D_OK);
    CHECK(IDirect3DSurface9_GetPrivateData(s, &tag, &got, &size) == D3DERR_NOTFOUND);
    CHECK(IDirect3DSurface9_GetType(s) == D3DRTYPE_SURFACE);
#ifdef _WIN32
    /* GDI draws black on the surface. */
    {
      D3DLOCKED_RECT lr;
      CHECK(IDirect3DSurface9_GetDC(s, &dc) == D3D_OK && dc != NULL);
      CHECK(IDirect3DSurface9_LockRect(s, &lr, NULL, 0) == D3DERR_INVALIDCALL);
      CHECK(PatBlt(dc, 0, 0, 4, 4, BLACKNESS));
      CHECK(IDirect3DSurface9_ReleaseDC(s, dc) == D3D_OK);
      CHECK(IDirect3DSurface9_LockRect(s, &lr, NULL, 0) == D3D_OK);
      CHECK(*(WORD *)lr.pBits == 0);
      IDirect3DSurface9_UnlockRect(s);
    }
#else
    CHECK(IDirect3DSurface9_GetDC(s, &dc) == D3DERR_INVALIDCALL && dc == NULL);
#endif
    CHECK(IDirect3DSurface9_ReleaseDC(s, dc) == D3DERR_INVALIDCALL);
    IDirect3DSurface9_Release(s);
  }
}

/* Tests the 9Ex object and device. */
static void test_ex(void) {
  IDirect3D9Ex *d3d = NULL;
  IDirect3DDevice9Ex *dev = NULL;
  D3DPRESENT_PARAMETERS pp;
  D3DDISPLAYMODEEX mode;
  LUID luid;
  INT prio = 1;
  UINT lat = 0;
  CHECK(Direct3DCreate9Ex(D3D_SDK_VERSION + 1, &d3d) == D3DERR_NOTAVAILABLE);
  CHECK(Direct3DCreate9Ex(D3D_SDK_VERSION, &d3d) == D3D_OK);
  if (!d3d)
    return;
  memset(&mode, 0, sizeof(mode));
  mode.Size = sizeof(mode);
  CHECK(IDirect3D9Ex_GetAdapterDisplayModeEx(d3d, 0, &mode, NULL) == D3D_OK);
  CHECK(mode.Width > 0);
  CHECK(IDirect3D9Ex_GetAdapterLUID(d3d, 0, &luid) == D3D_OK);
  make_params(&pp);
  CHECK(IDirect3D9Ex_CreateDeviceEx(d3d, 0, D3DDEVTYPE_HAL, NULL,
                                    D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &mode, &dev) ==
        D3DERR_INVALIDCALL);
  CHECK(IDirect3D9Ex_CreateDeviceEx(d3d, 0, D3DDEVTYPE_HAL, NULL,
                                    D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, NULL, &dev) ==
        D3D_OK);
  if (dev) {
    CHECK(IDirect3DDevice9Ex_Clear(dev, 0, NULL, D3DCLEAR_TARGET, 0x00FF00, 1.0f, 0) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_PresentEx(dev, NULL, NULL, NULL, NULL, 0) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_SetGPUThreadPriority(dev, 3) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_GetGPUThreadPriority(dev, &prio) == D3D_OK && prio == 3);
    CHECK(IDirect3DDevice9Ex_SetMaximumFrameLatency(dev, 2) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_GetMaximumFrameLatency(dev, &lat) == D3D_OK && lat == 2);
    CHECK(IDirect3DDevice9Ex_CheckDeviceState(dev, NULL) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_ResetEx(dev, &pp, NULL) == D3D_OK);
    CHECK(IDirect3DDevice9Ex_Release(dev) == 0);
  }
  CHECK(IDirect3D9Ex_Release(d3d) == 0);
}

int main(void) {
  IDirect3D9 *d3d;
  IDirect3DDevice9 *dev;
  CHECK(Direct3DCreate9(D3D_SDK_VERSION + 1) == NULL);
  d3d = Direct3DCreate9(D3D_SDK_VERSION);
  CHECK(d3d != NULL);
  if (!d3d)
    return DONE("d3d9");
  test_object(d3d);
  dev = make_device(d3d);
  if (dev) {
    test_draws(dev);
    test_buffers(dev);
    test_declaration(dev);
    test_shaders(dev);
    test_shader_models(dev);
    test_srgb(d3d, dev);
    test_textures(dev);
    test_autogen(dev);
    test_raster(dev);
    test_queries(dev);
    test_surfaces(dev);
    test_state_blocks(dev);
    test_instancing(dev);
    test_misc(dev);
    CHECK(IDirect3DDevice9_Release(dev) == 0);
  }
  CHECK(IDirect3D9_Release(d3d) == 0);
  test_ex();
  return DONE("d3d9");
}
