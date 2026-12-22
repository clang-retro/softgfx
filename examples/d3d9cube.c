/* d3d9cube.c - a Direct3D 9 example for the platforms of softgfx.
 *
 * It uses Direct3DCreate9, IDirect3D9 and IDirect3DDevice9 in a window.
 * A vertex buffer and an index buffer hold a cube. A vertex declaration
 * gives the layout of the vertices. A texture with
 * D3DUSAGE_AUTOGENMIPMAP holds a checker pattern: the device makes its
 * mipmaps. A directional light and a material light the cube. Two
 * texture stages mix the texture with the light and with a color that
 * changes. A state block object keeps the states of the frame, and the
 * scissor rectangle keeps the frame inside a border. Push Esc to stop.
 *
 *   d3d9cube [frames] [shaders | sm3]
 *
 * With frames, it stops after that number of frames and writes
 * "d3d9cube: N frames" (for the tests). With "shaders", a vertex shader
 * (vs_1_1 with dcl instructions) transforms and lights the cube and a
 * pixel shader (ps_1_4) mixes the texture with the light and the
 * color. With "sm3", a vs_3_0 vertex shader and a ps_3_0 pixel shader
 * do the same, but the pixel shader calculates the light for each
 * pixel.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <d3d9.h>
#include <softgfx.h>

#define W 320
#define H 240
#define TEX 64

/* The vertex declaration of the cube: a position, a normal and one set
 * of texture coordinates. */
static const D3DVERTEXELEMENT9 cube_decl[] = {
    {0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
    {0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0},
    {0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
    D3DDECL_END()};

/* A vertex of the cube. */
typedef struct {
  float x, y, z;
  float nx, ny, nz;
  float u, v;
} cube_vertex;

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3d9cube: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Sets m to the identity matrix. */
static void identity(D3DMATRIX *m) {
  memset(m, 0, sizeof(*m));
  m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

/* Sets m to a rotation by a about the y axis and by a / 2 about the x
 * axis. */
static void rotation(D3DMATRIX *m, float a) {
  float cy = cosf(a), sy = sinf(a), cx = cosf(a * 0.5f), sx = sinf(a * 0.5f);
  identity(m);
  m->_11 = cy;
  m->_13 = -sy;
  m->_21 = sx * sy;
  m->_22 = cx;
  m->_23 = sx * cy;
  m->_31 = cx * sy;
  m->_32 = -sx;
  m->_33 = cx * cy;
}

/* Sets out to a * b. out can be a or b. */
static void mat_mul(D3DMATRIX *out, const D3DMATRIX *a, const D3DMATRIX *b) {
  D3DMATRIX r;
  const float *pa = &a->_11, *pb = &b->_11;
  float *pr = &r._11;
  int i, j;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      pr[4 * i + j] = pa[4 * i] * pb[j] + pa[4 * i + 1] * pb[4 + j] + pa[4 * i + 2] * pb[8 + j] +
                      pa[4 * i + 3] * pb[12 + j];
  *out = r;
}

/* Writes the columns of m to c (the rows of the m4x4 instruction). */
static void columns(float *c, const D3DMATRIX *m) {
  const float *p = &m->_11;
  int i, j;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      c[4 * i + j] = p[4 * j + i];
}

/* The tokens of the shaders: an instruction, a destination register
 * (type, number, write mask) and a source register. Bits 28 to 30 and
 * 11 to 12 hold the register type. */
#define REG(type, n) \
  (0x80000000UL | (((DWORD)(type) & 7) << 28) | (((DWORD)(type) & 0x18) << 8) | (n))
#define DST(type, n, mask) (REG(type, n) | ((DWORD)(mask) << 16))
#define SRC(type, n) (REG(type, n) | D3DSP_NOSWIZZLE)
#define SRC_X(type, n) (REG(type, n) | D3DSP_REPLICATERED)
#define DCL(usage) (0x80000000UL | (DWORD)(usage))

/* vs_1_1. The dcl instructions connect the position to v0, the normal
 * to v3 and the texture coordinates to v7. c0 to c3: the columns of world * view * projection. c4 to c6:
 * the columns of the world matrix. c7: the direction to the light. c8:
 * the ambient color.
 *   m4x4 oPos, v0, c0
 *   m3x3 r0.xyz, v3, c4
 *   dp3 r1.x, r0, c7
 *   max r1.x, r1.x, c8.w     (c8.w is 0)
 *   add oD0, c8, r1.x
 *   mov oT0.xy, v7 */
static const DWORD vs_func[] = {
    D3DVS_VERSION(1, 1),
    D3DSIO_DCL, DCL(D3DDECLUSAGE_POSITION), DST(D3DSPR_INPUT, 0, 15),
    D3DSIO_DCL, DCL(D3DDECLUSAGE_NORMAL), DST(D3DSPR_INPUT, 3, 15),
    D3DSIO_DCL, DCL(D3DDECLUSAGE_TEXCOORD), DST(D3DSPR_INPUT, 7, 15),
    D3DSIO_M4x4, DST(D3DSPR_RASTOUT, 0, 15), SRC(D3DSPR_INPUT, 0), SRC(D3DSPR_CONST, 0),
    D3DSIO_M3x3, DST(D3DSPR_TEMP, 0, 7), SRC(D3DSPR_INPUT, 3), SRC(D3DSPR_CONST, 4),
    D3DSIO_DP3, DST(D3DSPR_TEMP, 1, 1), SRC(D3DSPR_TEMP, 0), SRC(D3DSPR_CONST, 7),
    D3DSIO_MAX, DST(D3DSPR_TEMP, 1, 1), SRC(D3DSPR_TEMP, 1),
    (SRC(D3DSPR_CONST, 8) & ~D3DSP_SWIZZLE_MASK) | D3DSP_REPLICATEALPHA,
    D3DSIO_ADD, DST(D3DSPR_ATTROUT, 0, 15), SRC(D3DSPR_CONST, 8), SRC_X(D3DSPR_TEMP, 1),
    D3DSIO_MOV, DST(D3DSPR_TEXCRDOUT, 0, 3), SRC(D3DSPR_INPUT, 7),
    D3DSIO_END};

/* ps_1_4. c0: the part of the color, c1: the color.
 *   texld r0, t0
 *   mul r0, r0, v0
 *   lrp r0.rgb, c0, c1, r0 */
static const DWORD ps_func[] = {
    D3DPS_VERSION(1, 4),
    D3DSIO_TEX, DST(D3DSPR_TEMP, 0, 15), SRC(D3DSPR_TEXTURE, 0),
    D3DSIO_MUL, DST(D3DSPR_TEMP, 0, 15), SRC(D3DSPR_TEMP, 0), SRC(D3DSPR_INPUT, 0),
    D3DSIO_LRP, DST(D3DSPR_TEMP, 0, 7), SRC(D3DSPR_CONST, 0), SRC(D3DSPR_CONST, 1),
    SRC(D3DSPR_TEMP, 0),
    D3DSIO_END};

/* Shader model 3: an instruction token with its length in tokens and
 * a dcl usage token. */
#define INS(op, n) ((DWORD)(op) | ((DWORD)(n) << D3DSI_INSTLENGTH_SHIFT))
#define DCL3(usage, i) (0x80000000UL | (DWORD)(usage) | ((DWORD)(i) << 16))

/* vs_3_0. The same constants as vs_1_1. The world normal goes to the
 * pixel shader as TEXCOORD1.
 *   dcl_position v0, dcl_normal v1, dcl_texcoord v2
 *   dcl_position o0, dcl_texcoord o1.xy, dcl_texcoord1 o2.xyz
 *   m4x4 o0, v0, c0
 *   m3x3 o2.xyz, v1, c4
 *   mov o1.xy, v2 */
static const DWORD vs3_func[] = {
    D3DVS_VERSION(3, 0),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_POSITION, 0), DST(D3DSPR_INPUT, 0, 15),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_NORMAL, 0), DST(D3DSPR_INPUT, 1, 15),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_TEXCOORD, 0), DST(D3DSPR_INPUT, 2, 15),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_POSITION, 0), DST(D3DSPR_OUTPUT, 0, 15),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_TEXCOORD, 0), DST(D3DSPR_OUTPUT, 1, 3),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_TEXCOORD, 1), DST(D3DSPR_OUTPUT, 2, 7),
    INS(D3DSIO_M4x4, 3), DST(D3DSPR_OUTPUT, 0, 15), SRC(D3DSPR_INPUT, 0), SRC(D3DSPR_CONST, 0),
    INS(D3DSIO_M3x3, 3), DST(D3DSPR_OUTPUT, 2, 7), SRC(D3DSPR_INPUT, 1), SRC(D3DSPR_CONST, 4),
    INS(D3DSIO_MOV, 2), DST(D3DSPR_OUTPUT, 1, 3), SRC(D3DSPR_INPUT, 2),
    D3DSIO_END};

/* ps_3_0. c0: the part of the color, c1: the color, c2: the direction
 * to the light, c3: the ambient color.
 *   dcl_texcoord v0.xy, dcl_texcoord1 v1.xyz, dcl_2d s0
 *   nrm r1.xyz, v1
 *   dp3_sat r1.x, r1, c2
 *   add r1, c3, r1.x
 *   texld r0, v0, s0
 *   mul r0, r0, r1
 *   lrp r0.rgb, c0, c1, r0
 *   mov oC0, r0 */
static const DWORD ps3_func[] = {
    D3DPS_VERSION(3, 0),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_TEXCOORD, 0), DST(D3DSPR_INPUT, 0, 3),
    INS(D3DSIO_DCL, 2), DCL3(D3DDECLUSAGE_TEXCOORD, 1), DST(D3DSPR_INPUT, 1, 7),
    INS(D3DSIO_DCL, 2), 0x80000000UL | (DWORD)D3DSTT_2D, DST(D3DSPR_SAMPLER, 0, 15),
    INS(D3DSIO_NRM, 2), DST(D3DSPR_TEMP, 1, 7), SRC(D3DSPR_INPUT, 1),
    INS(D3DSIO_DP3, 3), DST(D3DSPR_TEMP, 1, 1) | D3DSPDM_SATURATE, SRC(D3DSPR_TEMP, 1),
    SRC(D3DSPR_CONST, 2),
    INS(D3DSIO_ADD, 3), DST(D3DSPR_TEMP, 1, 15), SRC(D3DSPR_CONST, 3), SRC_X(D3DSPR_TEMP, 1),
    INS(D3DSIO_TEX, 3), DST(D3DSPR_TEMP, 0, 15), SRC(D3DSPR_INPUT, 0), SRC(D3DSPR_SAMPLER, 0),
    INS(D3DSIO_MUL, 3), DST(D3DSPR_TEMP, 0, 15), SRC(D3DSPR_TEMP, 0), SRC(D3DSPR_TEMP, 1),
    INS(D3DSIO_LRP, 4), DST(D3DSPR_TEMP, 0, 7), SRC(D3DSPR_CONST, 0), SRC(D3DSPR_CONST, 1),
    SRC(D3DSPR_TEMP, 0),
    INS(D3DSIO_MOV, 2), DST(D3DSPR_COLOROUT, 0, 15), SRC(D3DSPR_TEMP, 0),
    D3DSIO_END};

/* Sets the shaders and their constants for the world matrix world, the
 * camera view * proj and the color c (0 to 1). */
static void set_shaders(IDirect3DDevice9 *dev, IDirect3DVertexShader9 *vs,
                        IDirect3DPixelShader9 *ps, const D3DMATRIX *world,
                        const D3DMATRIX *vp, const float *c) {
  static const float light[8] = {-0.4f, 0.6f, -1.0f, 0.0f, 0.19f, 0.19f, 0.19f, 0.0f};
  static const float part[4] = {0.3f, 0.3f, 0.3f, 0.3f};
  D3DMATRIX wvp;
  float k[16];
  mat_mul(&wvp, world, vp);
  columns(k, &wvp);
  IDirect3DDevice9_SetVertexShaderConstantF(dev, 0, k, 4);
  columns(k, world);
  IDirect3DDevice9_SetVertexShaderConstantF(dev, 4, k, 3);
  IDirect3DDevice9_SetVertexShaderConstantF(dev, 7, light, 2);
  IDirect3DDevice9_SetPixelShaderConstantF(dev, 0, part, 1);
  IDirect3DDevice9_SetPixelShaderConstantF(dev, 1, c, 1);
  {
    /* For ps_3_0: the normalized direction to the light and the
     * ambient color. */
    float len = sqrtf(light[0] * light[0] + light[1] * light[1] + light[2] * light[2]);
    float pl[8] = {light[0] / len, light[1] / len, light[2] / len, 0.0f,
                   light[4], light[5], light[6], 1.0f};
    IDirect3DDevice9_SetPixelShaderConstantF(dev, 2, pl, 2);
  }
  IDirect3DDevice9_SetVertexShader(dev, vs);
  IDirect3DDevice9_SetPixelShader(dev, ps);
}

/* Sets m to a left-handed perspective projection. */
static void perspective(D3DMATRIX *m, float fov, float aspect, float zn, float zf) {
  float ys = 1.0f / tanf(fov * 0.5f);
  memset(m, 0, sizeof(*m));
  m->_11 = ys / aspect;
  m->_22 = ys;
  m->_33 = zf / (zf - zn);
  m->_34 = 1.0f;
  m->_43 = -zn * zf / (zf - zn);
}

/* Fills the 24 vertices (4 for each face) and the 36 indices of a cube. */
static void make_cube(cube_vertex *v, WORD *idx) {
  /* The normal and two axes of each face, so that the corners go
   * clockwise when the face is in front. */
  static const float n[6][3] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
  static const float ua[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}};
  static const float va[6][3] = {{0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, -1}};
  int f, k;
  for (f = 0; f < 6; f++) {
    float ux = ua[f][0], uy = ua[f][1], uz = ua[f][2];
    float vx = va[f][0], vy = va[f][1], vz = va[f][2];
    for (k = 0; k < 4; k++) {
      float su = k & 1 ? 1.0f : -1.0f, sv = k & 2 ? -1.0f : 1.0f;
      cube_vertex *p = &v[f * 4 + k];
      p->x = n[f][0] + su * ux + sv * vx;
      p->y = n[f][1] + su * uy + sv * vy;
      p->z = n[f][2] + su * uz + sv * vz;
      p->nx = n[f][0];
      p->ny = n[f][1];
      p->nz = n[f][2];
      p->u = k & 1 ? 1.0f : 0.0f;
      p->v = k & 2 ? 1.0f : 0.0f;
    }
    idx[f * 6 + 0] = (WORD)(f * 4 + 0);
    idx[f * 6 + 1] = (WORD)(f * 4 + 1);
    idx[f * 6 + 2] = (WORD)(f * 4 + 2);
    idx[f * 6 + 3] = (WORD)(f * 4 + 2);
    idx[f * 6 + 4] = (WORD)(f * 4 + 1);
    idx[f * 6 + 5] = (WORD)(f * 4 + 3);
  }
}

/* Makes a texture with a checker pattern. The device makes the mipmap
 * levels from level 0. */
static IDirect3DTexture9 *make_texture(IDirect3DDevice9 *dev) {
  IDirect3DTexture9 *t = NULL;
  D3DLOCKED_RECT lr;
  int x, y, cell = TEX / 4;
  if (FAILED(IDirect3DDevice9_CreateTexture(dev, TEX, TEX, 0, D3DUSAGE_AUTOGENMIPMAP,
                                            D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &t, NULL)))
    return NULL;
  if (FAILED(IDirect3DTexture9_LockRect(t, 0, &lr, NULL, 0)))
    return t;
  for (y = 0; y < TEX; y++) {
    DWORD *row = (DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch);
    for (x = 0; x < TEX; x++)
      row[x] = ((x / cell + y / cell) & 1) ? 0xFFE0E0E0 : 0xFF4060C0;
  }
  IDirect3DTexture9_UnlockRect(t, 0);
  return t;
}

int main(int argc, char **argv) {
  IDirect3D9 *d3d;
  IDirect3DDevice9 *dev = NULL;
  IDirect3DVertexBuffer9 *vb = NULL;
  IDirect3DIndexBuffer9 *ib = NULL;
  IDirect3DVertexDeclaration9 *decl = NULL;
  IDirect3DStateBlock9 *block = NULL;
  IDirect3DVertexShader9 *vs = NULL;
  IDirect3DPixelShader9 *ps = NULL;
  IDirect3DTexture9 *tex;
  D3DPRESENT_PARAMETERS pp;
  D3DMATERIAL9 m;
  D3DLIGHT9 l;
  D3DMATRIX world, view, proj;
  D3DMATRIX vp;
  RECT border;
  HRESULT hr;
  HWND hwnd;
  void *data;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t;
  int sm3 = argc > 2 && !strcmp(argv[2], "sm3");
  int shaders = sm3 || (argc > 2 && !strcmp(argv[2], "shaders"));

  hwnd = SgfxCreateWindow("softgfx Direct3D 9 cube", W, H);
  if (!hwnd) {
    printf("d3d9cube: no window\n");
    return 1;
  }
  d3d = Direct3DCreate9(D3D_SDK_VERSION);
  if (!d3d)
    return fail("Direct3DCreate9", E_FAIL);
  memset(&pp, 0, sizeof(pp));
  pp.Windowed = TRUE;
  pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
  pp.BackBufferFormat = D3DFMT_UNKNOWN; /* the format of the display */
  pp.EnableAutoDepthStencil = TRUE;
  pp.AutoDepthStencilFormat = D3DFMT_D16;
  hr = IDirect3D9_CreateDevice(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
                               D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
  if (FAILED(hr))
    return fail("CreateDevice", hr);

  /* The cube. */
  hr = IDirect3DDevice9_CreateVertexBuffer(dev, 24 * sizeof(cube_vertex), D3DUSAGE_WRITEONLY, 0,
                                           D3DPOOL_MANAGED, &vb, NULL);
  if (FAILED(hr))
    return fail("CreateVertexBuffer", hr);
  hr = IDirect3DDevice9_CreateIndexBuffer(dev, 36 * sizeof(WORD), D3DUSAGE_WRITEONLY,
                                          D3DFMT_INDEX16, D3DPOOL_MANAGED, &ib, NULL);
  if (FAILED(hr))
    return fail("CreateIndexBuffer", hr);
  {
    void *idx;
    IDirect3DVertexBuffer9_Lock(vb, 0, 0, &data, 0);
    IDirect3DIndexBuffer9_Lock(ib, 0, 0, &idx, 0);
    make_cube((cube_vertex *)data, (WORD *)idx);
    IDirect3DIndexBuffer9_Unlock(ib);
    IDirect3DVertexBuffer9_Unlock(vb);
  }
  hr = IDirect3DDevice9_CreateVertexDeclaration(dev, cube_decl, &decl);
  if (FAILED(hr))
    return fail("CreateVertexDeclaration", hr);
  tex = make_texture(dev);
  if (!tex)
    return fail("the texture", E_FAIL);

  /* The light and the material. */
  memset(&m, 0, sizeof(m));
  m.Diffuse.r = m.Diffuse.g = m.Diffuse.b = m.Diffuse.a = 1.0f;
  m.Ambient = m.Diffuse;
  IDirect3DDevice9_SetMaterial(dev, &m);
  memset(&l, 0, sizeof(l));
  l.Type = D3DLIGHT_DIRECTIONAL;
  l.Diffuse.r = l.Diffuse.g = l.Diffuse.b = 1.0f;
  l.Direction.x = 0.4f;
  l.Direction.y = -0.6f;
  l.Direction.z = 1.0f;
  IDirect3DDevice9_SetLight(dev, 0, &l);
  IDirect3DDevice9_LightEnable(dev, 0, TRUE);

  /* Record the states of the frame in a state block. */
  IDirect3DDevice9_BeginStateBlock(dev);
  IDirect3DDevice9_SetRenderState(dev, D3DRS_LIGHTING, TRUE);
  IDirect3DDevice9_SetRenderState(dev, D3DRS_AMBIENT, 0x00303030);
  IDirect3DDevice9_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE);
  IDirect3DDevice9_SetTexture(dev, 0, (IDirect3DBaseTexture9 *)tex);
  IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
  IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  IDirect3DDevice9_SetTextureStageState(dev, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
  IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice9_SetSamplerState(dev, 0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice9_SetTextureStageState(dev, 1, D3DTSS_COLOROP, D3DTOP_LERP);
  IDirect3DDevice9_SetTextureStageState(dev, 1, D3DTSS_COLORARG0, D3DTA_DIFFUSE);
  IDirect3DDevice9_SetTextureStageState(dev, 1, D3DTSS_COLORARG1, D3DTA_CURRENT);
  IDirect3DDevice9_SetTextureStageState(dev, 1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
  IDirect3DDevice9_SetRenderState(dev, D3DRS_SCISSORTESTENABLE, TRUE);
  IDirect3DDevice9_SetVertexDeclaration(dev, decl);
  IDirect3DDevice9_SetStreamSource(dev, 0, vb, 0, sizeof(cube_vertex));
  IDirect3DDevice9_SetIndices(dev, ib);
  hr = IDirect3DDevice9_EndStateBlock(dev, &block);
  if (FAILED(hr))
    return fail("EndStateBlock", hr);

  /* The camera is 5 units in front of the cube. */
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)pp.BackBufferWidth / (float)pp.BackBufferHeight, 1.0f, 20.0f);
  IDirect3DDevice9_SetTransform(dev, D3DTS_VIEW, &view);
  IDirect3DDevice9_SetTransform(dev, D3DTS_PROJECTION, &proj);
  mat_mul(&vp, &view, &proj);
  border.left = border.top = 8;
  border.right = (LONG)pp.BackBufferWidth - 8;
  border.bottom = (LONG)pp.BackBufferHeight - 8;
  IDirect3DDevice9_SetScissorRect(dev, &border);
  if (shaders) {
    hr = IDirect3DDevice9_CreateVertexShader(dev, sm3 ? vs3_func : vs_func, &vs);
    if (FAILED(hr))
      return fail("CreateVertexShader", hr);
    hr = IDirect3DDevice9_CreatePixelShader(dev, sm3 ? ps3_func : ps_func, &ps);
    if (FAILED(hr))
      return fail("CreatePixelShader", hr);
  }

  for (t = 0; !frames || t < frames; t++) {
    float a = (float)t * 0.03f;
    DWORD g = (DWORD)(127.0f + 127.0f * sinf(a));
    if (!SgfxPumpEvents(hwnd) || SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    IDirect3DStateBlock9_Apply(block);
    IDirect3DDevice9_SetRenderState(dev, D3DRS_TEXTUREFACTOR, D3DCOLOR_XRGB(255 - g, g, 128));
    rotation(&world, a);
    IDirect3DDevice9_SetTransform(dev, D3DTS_WORLD, &world);
    if (shaders) {
      float c[4];
      c[0] = (255 - g) / 255.0f;
      c[1] = g / 255.0f;
      c[2] = 0.5f;
      c[3] = 1.0f;
      set_shaders(dev, vs, ps, &world, &vp, c);
    }
    /* The first clear fills the border. The scissor test is on for the
     * second clear and the cube. */
    IDirect3DDevice9_SetRenderState(dev, D3DRS_SCISSORTESTENABLE, FALSE);
    IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET, D3DCOLOR_XRGB(60, 60, 60), 1.0f, 0);
    IDirect3DDevice9_SetRenderState(dev, D3DRS_SCISSORTESTENABLE, TRUE);
    IDirect3DDevice9_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                           D3DCOLOR_XRGB(20, 20, 40), 1.0f, 0);
    if (FAILED(IDirect3DDevice9_BeginScene(dev)))
      break;
    IDirect3DDevice9_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 0, 24, 0, 12);
    IDirect3DDevice9_EndScene(dev);
    IDirect3DDevice9_Present(dev, NULL, NULL, NULL, NULL);
  }

  /* Give back the references of the device before its release. */
  IDirect3DStateBlock9_Release(block);
  if (shaders) {
    IDirect3DVertexShader9_Release(vs);
    IDirect3DPixelShader9_Release(ps);
  }
  IDirect3DDevice9_SetTexture(dev, 0, NULL);
  IDirect3DDevice9_SetStreamSource(dev, 0, NULL, 0, 0);
  IDirect3DDevice9_SetIndices(dev, NULL);
  IDirect3DVertexDeclaration9_Release(decl);
  IDirect3DTexture9_Release(tex);
  IDirect3DIndexBuffer9_Release(ib);
  IDirect3DVertexBuffer9_Release(vb);
  IDirect3DDevice9_Release(dev);
  IDirect3D9_Release(d3d);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d3d9cube: %d frames\n", t);
  return 0;
}
