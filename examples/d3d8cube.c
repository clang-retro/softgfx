/* d3d8cube.c - a Direct3D 8 example for the platforms of softgfx.
 *
 * It uses Direct3DCreate8, IDirect3D8 and IDirect3DDevice8 in a window.
 * A vertex buffer and an index buffer hold a cube. A managed texture
 * holds a checker pattern with mipmaps. A directional light and a
 * material light the cube. Two texture stages mix the texture with the
 * light and with a color that changes. A state block keeps the states
 * of the frame. Push Esc to stop.
 *
 *   d3d8cube [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d3d8cube: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <d3d8.h>
#include <softgfx.h>

#define W 320
#define H 240
#define TEX 64

/* The vertex format of the cube: a position, a normal and one set of
 * texture coordinates. */
#define CUBE_FVF (D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1)

/* A vertex of the cube. */
typedef struct {
  float x, y, z;
  float nx, ny, nz;
  float u, v;
} cube_vertex;

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("d3d8cube: %s failed (0x%08lx)\n", what, (unsigned long)hr);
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

/* Makes a texture with a checker pattern in each mipmap level. */
static IDirect3DTexture8 *make_texture(IDirect3DDevice8 *dev) {
  IDirect3DTexture8 *t = NULL;
  DWORD lvl, n;
  if (FAILED(IDirect3DDevice8_CreateTexture(dev, TEX, TEX, 0, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED,
                                            &t)))
    return NULL;
  n = IDirect3DTexture8_GetLevelCount(t);
  for (lvl = 0; lvl < n; lvl++) {
    D3DLOCKED_RECT lr;
    int x, y, size = TEX >> lvl, cell = size / 4 ? size / 4 : 1;
    if (FAILED(IDirect3DTexture8_LockRect(t, lvl, &lr, NULL, 0)))
      break;
    for (y = 0; y < size; y++) {
      DWORD *row = (DWORD *)(void *)((BYTE *)lr.pBits + y * lr.Pitch);
      for (x = 0; x < size; x++)
        row[x] = ((x / cell + y / cell) & 1) ? 0xFFE0E0E0 : 0xFF4060C0;
    }
    IDirect3DTexture8_UnlockRect(t, lvl);
  }
  return t;
}

int main(int argc, char **argv) {
  IDirect3D8 *d3d;
  IDirect3DDevice8 *dev = NULL;
  IDirect3DVertexBuffer8 *vb = NULL;
  IDirect3DIndexBuffer8 *ib = NULL;
  IDirect3DTexture8 *tex;
  D3DPRESENT_PARAMETERS pp;
  D3DMATERIAL8 m;
  D3DLIGHT8 l;
  D3DMATRIX world, view, proj;
  DWORD block = 0;
  HRESULT hr;
  HWND hwnd;
  BYTE *data;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t;

  hwnd = SgfxCreateWindow("softgfx Direct3D 8 cube", W, H);
  if (!hwnd) {
    printf("d3d8cube: no window\n");
    return 1;
  }
  d3d = Direct3DCreate8(D3D_SDK_VERSION);
  if (!d3d)
    return fail("Direct3DCreate8", E_FAIL);
  memset(&pp, 0, sizeof(pp));
  pp.Windowed = TRUE;
  pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
  pp.BackBufferFormat = D3DFMT_UNKNOWN; /* the format of the display */
  pp.EnableAutoDepthStencil = TRUE;
  pp.AutoDepthStencilFormat = D3DFMT_D16;
  hr = IDirect3D8_CreateDevice(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
                               D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
  if (FAILED(hr))
    return fail("CreateDevice", hr);

  /* The cube. */
  hr = IDirect3DDevice8_CreateVertexBuffer(dev, 24 * sizeof(cube_vertex), D3DUSAGE_WRITEONLY,
                                           CUBE_FVF, D3DPOOL_MANAGED, &vb);
  if (FAILED(hr))
    return fail("CreateVertexBuffer", hr);
  hr = IDirect3DDevice8_CreateIndexBuffer(dev, 36 * sizeof(WORD), D3DUSAGE_WRITEONLY,
                                          D3DFMT_INDEX16, D3DPOOL_MANAGED, &ib);
  if (FAILED(hr))
    return fail("CreateIndexBuffer", hr);
  {
    BYTE *idx;
    IDirect3DVertexBuffer8_Lock(vb, 0, 0, &data, 0);
    IDirect3DIndexBuffer8_Lock(ib, 0, 0, &idx, 0);
    make_cube((cube_vertex *)(void *)data, (WORD *)(void *)idx);
    IDirect3DIndexBuffer8_Unlock(ib);
    IDirect3DVertexBuffer8_Unlock(vb);
  }
  tex = make_texture(dev);
  if (!tex)
    return fail("the texture", E_FAIL);

  /* The light and the material. */
  memset(&m, 0, sizeof(m));
  m.Diffuse.r = m.Diffuse.g = m.Diffuse.b = m.Diffuse.a = 1.0f;
  m.Ambient = m.Diffuse;
  IDirect3DDevice8_SetMaterial(dev, &m);
  memset(&l, 0, sizeof(l));
  l.Type = D3DLIGHT_DIRECTIONAL;
  l.Diffuse.r = l.Diffuse.g = l.Diffuse.b = 1.0f;
  l.Direction.x = 0.4f;
  l.Direction.y = -0.6f;
  l.Direction.z = 1.0f;
  IDirect3DDevice8_SetLight(dev, 0, &l);
  IDirect3DDevice8_LightEnable(dev, 0, TRUE);

  /* Record the states of the frame in a state block. */
  IDirect3DDevice8_BeginStateBlock(dev);
  IDirect3DDevice8_SetRenderState(dev, D3DRS_LIGHTING, TRUE);
  IDirect3DDevice8_SetRenderState(dev, D3DRS_AMBIENT, 0x00303030);
  IDirect3DDevice8_SetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE);
  IDirect3DDevice8_SetTexture(dev, 0, (IDirect3DBaseTexture8 *)tex);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice8_SetTextureStageState(dev, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
  IDirect3DDevice8_SetTextureStageState(dev, 1, D3DTSS_COLOROP, D3DTOP_LERP);
  IDirect3DDevice8_SetTextureStageState(dev, 1, D3DTSS_COLORARG0, D3DTA_DIFFUSE);
  IDirect3DDevice8_SetTextureStageState(dev, 1, D3DTSS_COLORARG1, D3DTA_CURRENT);
  IDirect3DDevice8_SetTextureStageState(dev, 1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
  IDirect3DDevice8_SetVertexShader(dev, CUBE_FVF);
  IDirect3DDevice8_SetStreamSource(dev, 0, vb, sizeof(cube_vertex));
  IDirect3DDevice8_SetIndices(dev, ib, 0);
  hr = IDirect3DDevice8_EndStateBlock(dev, &block);
  if (FAILED(hr))
    return fail("EndStateBlock", hr);

  /* The camera is 5 units in front of the cube. */
  identity(&view);
  view._43 = 5.0f;
  perspective(&proj, 0.8f, (float)pp.BackBufferWidth / (float)pp.BackBufferHeight, 1.0f, 20.0f);
  IDirect3DDevice8_SetTransform(dev, D3DTS_VIEW, &view);
  IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &proj);

  for (t = 0; !frames || t < frames; t++) {
    float a = (float)t * 0.03f;
    DWORD g = (DWORD)(127.0f + 127.0f * sinf(a));
    if (!SgfxPumpEvents(hwnd) || SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    IDirect3DDevice8_ApplyStateBlock(dev, block);
    IDirect3DDevice8_SetRenderState(dev, D3DRS_TEXTUREFACTOR, D3DCOLOR_XRGB(255 - g, g, 128));
    rotation(&world, a);
    IDirect3DDevice8_SetTransform(dev, D3DTS_WORLD, &world);
    IDirect3DDevice8_Clear(dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                           D3DCOLOR_XRGB(20, 20, 40), 1.0f, 0);
    if (FAILED(IDirect3DDevice8_BeginScene(dev)))
      break;
    IDirect3DDevice8_DrawIndexedPrimitive(dev, D3DPT_TRIANGLELIST, 0, 24, 0, 12);
    IDirect3DDevice8_EndScene(dev);
    IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
  }

  /* Give back the references of the device before its release. */
  IDirect3DDevice8_DeleteStateBlock(dev, block);
  IDirect3DDevice8_SetTexture(dev, 0, NULL);
  IDirect3DDevice8_SetStreamSource(dev, 0, NULL, 0);
  IDirect3DDevice8_SetIndices(dev, NULL, 0);
  IDirect3DTexture8_Release(tex);
  IDirect3DIndexBuffer8_Release(ib);
  IDirect3DVertexBuffer8_Release(vb);
  IDirect3DDevice8_Release(dev);
  IDirect3D8_Release(d3d);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d3d8cube: %d frames\n", t);
  return 0;
}
