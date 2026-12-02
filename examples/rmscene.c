/* rmscene.c - a Direct3D retained mode example for the platforms of
 * softgfx.
 *
 * It sets a 16-bit mode, makes a primary surface with one back buffer,
 * and makes a retained mode device on the back buffer. The scene has a
 * turning cube with a checker texture, a pyramid that goes around the
 * cube with Gouraud shading, a floor in fog, an ambient light and two
 * lights in frames. The cube and the pyramid have shadows on the floor.
 * A ball (a progressive mesh from a DirectX file in memory) moves on a
 * path of an animation, and its detail changes. IDirect3DRM::Tick moves
 * the frames and draws the scene. Each frame flips the surfaces. Push
 * Esc to stop.
 *
 *   rmscene [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "rmscene: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <d3drmwin.h>
#include <softgfx.h>

#define TEX 32

/* The display modes to try, in order. */
static const int modes[][3] = {{320, 200, 16}, {320, 240, 16}, {640, 480, 16},
                               {320, 200, 32}, {640, 480, 32}};

/* The checker texture: 32 x 32 pixels in 32-bit RGB. */
static uint32_t texels[TEX * TEX];

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("rmscene: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Gives a vector. */
static D3DVECTOR vec(D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  D3DVECTOR v;
  v.x = x;
  v.y = y;
  v.z = z;
  return v;
}

/* Makes a cube of size 2 with texture coordinates on each face. */
static HRESULT make_cube(LPDIRECT3DRM rm, LPDIRECT3DRMMESHBUILDER *out) {
  /* The 6 faces: the normal, then the 4 corners clockwise as seen from
   * outside the cube. */
  static const float f[6][5][3] = {
      {{0, 0, -1}, {-1, 1, -1}, {1, 1, -1}, {1, -1, -1}, {-1, -1, -1}},
      {{0, 0, 1}, {1, 1, 1}, {-1, 1, 1}, {-1, -1, 1}, {1, -1, 1}},
      {{-1, 0, 0}, {-1, 1, 1}, {-1, 1, -1}, {-1, -1, -1}, {-1, -1, 1}},
      {{1, 0, 0}, {1, 1, -1}, {1, 1, 1}, {1, -1, 1}, {1, -1, -1}},
      {{0, 1, 0}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},
      {{0, -1, 0}, {-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}},
  };
  static const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
  D3DVECTOR v[24], n[6];
  DWORD data[6 * 9 + 1];
  LPDIRECT3DRMMESHBUILDER mb;
  HRESULT hr;
  int i, k, d = 0;
  for (i = 0; i < 6; i++) {
    n[i] = vec(f[i][0][0], f[i][0][1], f[i][0][2]);
    data[d++] = 4;
    for (k = 0; k < 4; k++) {
      v[i * 4 + k] = vec(f[i][k + 1][0], f[i][k + 1][1], f[i][k + 1][2]);
      data[d++] = (DWORD)(i * 4 + k);
      data[d++] = (DWORD)i;
    }
  }
  data[d] = 0;
  hr = IDirect3DRM_CreateMeshBuilder(rm, &mb);
  if (FAILED(hr))
    return hr;
  hr = IDirect3DRMMeshBuilder_AddFaces(mb, 24, v, 6, n, data, NULL);
  for (i = 0; i < 24; i++)
    IDirect3DRMMeshBuilder_SetTextureCoordinates(mb, (DWORD)i, uv[i % 4][0], uv[i % 4][1]);
  *out = mb;
  return hr;
}

/* Makes a pyramid with a color at each corner of its base. */
static HRESULT make_pyramid(LPDIRECT3DRM rm, LPDIRECT3DRMMESHBUILDER *out) {
  static D3DVECTOR v[5] = {{{0.0f}, {1.0f}, {0.0f}},
                           {{-0.7f}, {-0.5f}, {-0.7f}},
                           {{0.7f}, {-0.5f}, {-0.7f}},
                           {{0.7f}, {-0.5f}, {0.7f}},
                           {{-0.7f}, {-0.5f}, {0.7f}}};
  static DWORD data[] = {3, 0, 2, 1, 3, 0, 3, 2, 3, 0, 4, 3, 3, 0, 1, 4, 4, 1, 2, 3, 4, 0};
  static const D3DCOLOR colors[5] = {0xFFFFFFFFUL, 0xFFFF4040UL, 0xFF40FF40UL, 0xFF4040FFUL,
                                     0xFFFFFF40UL};
  LPDIRECT3DRMMESHBUILDER mb;
  HRESULT hr;
  int i;
  hr = IDirect3DRM_CreateMeshBuilder(rm, &mb);
  if (FAILED(hr))
    return hr;
  hr = IDirect3DRMMeshBuilder_AddFaces(mb, 5, v, 0, NULL, data, NULL);
  IDirect3DRMMeshBuilder_GenerateNormals(mb);
  for (i = 0; i < 5; i++)
    IDirect3DRMMeshBuilder_SetVertexColor(mb, (DWORD)i, colors[i]);
  IDirect3DRMMeshBuilder_SetColorSource(mb, D3DRMCOLOR_FROMVERTEX);
  *out = mb;
  return hr;
}

/* Makes a floor of 8 x 8 squares in two colors. */
static HRESULT make_floor(LPDIRECT3DRM rm, LPDIRECT3DRMMESHBUILDER *out) {
  LPDIRECT3DRMMESHBUILDER mb;
  LPDIRECT3DRMFACEARRAY faces = NULL;
  D3DVECTOR v[81], n = {{0.0f}, {1.0f}, {0.0f}};
  DWORD data[64 * 9 + 1];
  HRESULT hr;
  int x, z, d = 0;
  for (z = 0; z <= 8; z++)
    for (x = 0; x <= 8; x++)
      v[z * 9 + x] = vec((D3DVALUE)(x - 4) * 2.0f, 0.0f, (D3DVALUE)(z - 4) * 2.0f);
  for (z = 0; z < 8; z++)
    for (x = 0; x < 8; x++) {
      DWORD a = (DWORD)(z * 9 + x);
      data[d++] = 4;
      data[d++] = a + 9;
      data[d++] = 0;
      data[d++] = a + 10;
      data[d++] = 0;
      data[d++] = a + 1;
      data[d++] = 0;
      data[d++] = a;
      data[d++] = 0;
    }
  data[d] = 0;
  hr = IDirect3DRM_CreateMeshBuilder(rm, &mb);
  if (FAILED(hr))
    return hr;
  hr = IDirect3DRMMeshBuilder_AddFaces(mb, 81, v, 1, &n, data, &faces);
  if (SUCCEEDED(hr)) {
    DWORD i;
    for (i = 0; i < IDirect3DRMFaceArray_GetSize(faces); i++) {
      LPDIRECT3DRMFACE face;
      if (SUCCEEDED(IDirect3DRMFaceArray_GetElement(faces, i, &face))) {
        int dark = ((i % 8) + (i / 8)) & 1;
        IDirect3DRMFace_SetColorRGB(face, dark ? 0.2f : 0.7f, dark ? 0.3f : 0.7f,
                                    dark ? 0.5f : 0.8f);
        IDirect3DRMFace_Release(face);
      }
    }
    IDirect3DRMFaceArray_Release(faces);
  }
  *out = mb;
  return hr;
}

/* The text of the DirectX file of the ball. */
static char ball_x[16384];

/* Writes a DirectX file in the text format with a ball of radius 0.6:
 * 12 slices and 8 stacks. Gives the length of the text. */
static size_t make_ball_x(void) {
  const int sl = 12, st = 8;
  size_t n = 0;
  int i, j, nv = sl * (st - 1) + 2;
  n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "xof 0302txt 0032\nMesh Ball {\n%d;\n",
                        nv);
  n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "0.0;0.6;0.0;,\n");
  for (j = 1; j < st; j++)
    for (i = 0; i < sl; i++) {
      double a = 3.14159265 * j / st, b = 2.0 * 3.14159265 * i / sl;
      n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "%.4f;%.4f;%.4f;,\n",
                            0.6 * sin(a) * cos(b), 0.6 * cos(a), 0.6 * sin(a) * sin(b));
    }
  n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "0.0;-0.6;0.0;;\n%d;\n", sl * st);
  for (i = 0; i < sl; i++) {
    int a = 1 + i, b = 1 + (i + 1) % sl;
    n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "3;0,%d,%d;,\n", b, a);
  }
  for (j = 0; j < st - 2; j++)
    for (i = 0; i < sl; i++) {
      int a = 1 + j * sl + i, b = 1 + j * sl + (i + 1) % sl;
      n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "4;%d,%d,%d,%d;,\n", a, b, b + sl,
                            a + sl);
    }
  for (i = 0; i < sl; i++) {
    int a = 1 + (st - 2) * sl + i, b = 1 + (st - 2) * sl + (i + 1) % sl;
    n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "3;%d,%d,%d;%s\n", nv - 1, a, b,
                          i == sl - 1 ? ";" : ",");
  }
  n += (size_t)snprintf(ball_x + n, sizeof(ball_x) - n, "}\n");
  return n;
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary, back;
  LPDIRECT3DRM rm;
  LPDIRECT3DRMDEVICE dev;
  LPDIRECT3DRMVIEWPORT vp;
  LPDIRECT3DRMFRAME scene, camera, cube, orbit, pyr, floor_f, lf, pf, ball_f;
  LPDIRECT3DRM2 rm2;
  LPDIRECT3DRMPROGRESSIVEMESH ball = NULL;
  LPDIRECT3DRMANIMATION path;
  LPDIRECT3DRMVISUAL cube_sh, pyr_sh, ball_sh;
  D3DRMLOADMEMORY mem;
  LPDIRECT3DRMMESHBUILDER cube_mb, pyr_mb, floor_mb;
  LPDIRECT3DRMLIGHT amb, dir, point;
  LPDIRECT3DRMTEXTURE tex;
  LPDIRECT3DRMMATERIAL shiny;
  D3DRMIMAGE img;
  DDSURFACEDESC desc;
  DDSCAPS caps;
  HRESULT hr;
  HWND hwnd;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, x, y, w = 0, h = 0;

  hwnd = SgfxCreateWindow("softgfx retained mode scene", 320, 200);
  if (!hwnd) {
    printf("rmscene: no window\n");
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

  /* The retained mode device on the back buffer (it adds a Z-buffer). */
  hr = Direct3DRMCreate(&rm);
  if (FAILED(hr))
    return fail("Direct3DRMCreate", hr);
  hr = IDirect3DRM_CreateDeviceFromSurface(rm, NULL, dd, back, &dev);
  if (FAILED(hr))
    return fail("CreateDeviceFromSurface", hr);
  IDirect3DRMDevice_SetQuality(dev, D3DRMRENDER_GOURAUD);
  IDirect3DRMDevice_SetTextureQuality(dev, D3DRMTEXTURE_LINEAR);

  /* The frames: the scene, the camera and the objects. */
  IDirect3DRM_CreateFrame(rm, NULL, &scene);
  IDirect3DRM_CreateFrame(rm, scene, &camera);
  IDirect3DRM_CreateFrame(rm, scene, &cube);
  IDirect3DRM_CreateFrame(rm, scene, &orbit);
  IDirect3DRM_CreateFrame(rm, orbit, &pyr);
  IDirect3DRM_CreateFrame(rm, scene, &floor_f);
  IDirect3DRM_CreateFrame(rm, scene, &lf);
  IDirect3DRM_CreateFrame(rm, scene, &pf);
  IDirect3DRM_CreateFrame(rm, scene, &ball_f);
  IDirect3DRMFrame_SetSceneBackgroundRGB(scene, 0.1f, 0.1f, 0.25f);
  IDirect3DRMFrame_SetSceneFogEnable(scene, TRUE);
  IDirect3DRMFrame_SetSceneFogColor(scene, D3DRMCreateColorRGB(0.1f, 0.1f, 0.25f));
  IDirect3DRMFrame_SetSceneFogParams(scene, 8.0f, 22.0f, 1.0f);
  IDirect3DRMFrame_SetPosition(camera, scene, 0.0f, 3.0f, -8.0f);
  IDirect3DRMFrame_LookAt(camera, cube, scene, D3DRMCONSTRAIN_Z);
  IDirect3DRMFrame_SetPosition(floor_f, scene, 0.0f, -1.8f, 0.0f);
  IDirect3DRMFrame_SetPosition(pyr, orbit, 3.2f, 0.0f, 0.0f);
  /* The cube and the orbit turn in each Tick. */
  IDirect3DRMFrame_SetRotation(cube, scene, 0.3f, 1.0f, 0.2f, 0.03f);
  IDirect3DRMFrame_SetRotation(orbit, scene, 0.0f, 1.0f, 0.0f, -0.02f);
  IDirect3DRMFrame_SetRotation(pyr, orbit, 0.0f, 1.0f, 0.0f, 0.08f);

  /* The objects. */
  for (y = 0; y < TEX; y++)
    for (x = 0; x < TEX; x++)
      texels[y * TEX + x] = ((x / 8 + y / 8) & 1) ? 0xFFE0A030UL : 0xFF603010UL;
  memset(&img, 0, sizeof(img));
  img.width = TEX;
  img.height = TEX;
  img.aspectx = img.aspecty = 1;
  img.depth = 32;
  img.rgb = TRUE;
  img.bytes_per_line = TEX * 4;
  img.buffer1 = texels;
  img.red_mask = 0xFF0000UL;
  img.green_mask = 0xFF00UL;
  img.blue_mask = 0xFFUL;
  hr = IDirect3DRM_CreateTexture(rm, &img, &tex);
  if (FAILED(hr))
    return fail("CreateTexture", hr);
  hr = make_cube(rm, &cube_mb);
  if (FAILED(hr))
    return fail("the cube", hr);
  IDirect3DRMMeshBuilder_SetTexture(cube_mb, tex);
  IDirect3DRMMeshBuilder_SetQuality(cube_mb, D3DRMRENDER_FLAT);
  IDirect3DRM_CreateMaterial(rm, 16.0f, &shiny);
  hr = make_pyramid(rm, &pyr_mb);
  if (FAILED(hr))
    return fail("the pyramid", hr);
  IDirect3DRMMeshBuilder_SetMaterial(pyr_mb, shiny);
  hr = make_floor(rm, &floor_mb);
  if (FAILED(hr))
    return fail("the floor", hr);
  IDirect3DRMFrame_AddVisual(cube, (LPDIRECT3DRMVISUAL)cube_mb);
  IDirect3DRMFrame_AddVisual(pyr, (LPDIRECT3DRMVISUAL)pyr_mb);
  IDirect3DRMFrame_AddVisual(floor_f, (LPDIRECT3DRMVISUAL)floor_mb);

  /* The lights: ambient, a directional light from the top left, and a
   * red point light near the floor. */
  IDirect3DRM_CreateLightRGB(rm, D3DRMLIGHT_AMBIENT, 0.25f, 0.25f, 0.25f, &amb);
  IDirect3DRMFrame_AddLight(scene, amb);
  IDirect3DRM_CreateLightRGB(rm, D3DRMLIGHT_DIRECTIONAL, 0.9f, 0.9f, 0.8f, &dir);
  IDirect3DRMFrame_SetOrientation(lf, scene, 0.5f, -1.0f, 1.0f, 0.0f, 1.0f, 0.0f);
  IDirect3DRMFrame_AddLight(lf, dir);
  IDirect3DRM_CreateLightRGB(rm, D3DRMLIGHT_POINT, 1.0f, 0.3f, 0.2f, &point);
  IDirect3DRMLight_SetLinearAttenuation(point, 0.3f);
  IDirect3DRMFrame_SetPosition(pf, scene, -3.0f, -1.0f, -2.0f);
  IDirect3DRMFrame_AddLight(pf, point);

  /* The shadows of the cube and of the pyramid on the floor, from the
   * directional light. */
  hr = IDirect3DRM_CreateShadow(rm, (LPDIRECT3DRMVISUAL)cube_mb, dir, 0.0f, -1.79f, 0.0f, 0.0f,
                                1.0f, 0.0f, &cube_sh);
  if (FAILED(hr))
    return fail("CreateShadow", hr);
  IDirect3DRMFrame_AddVisual(cube, cube_sh);
  hr = IDirect3DRM_CreateShadow(rm, (LPDIRECT3DRMVISUAL)pyr_mb, dir, 0.0f, -1.79f, 0.0f, 0.0f,
                                1.0f, 0.0f, &pyr_sh);
  if (FAILED(hr))
    return fail("CreateShadow", hr);
  IDirect3DRMFrame_AddVisual(pyr, pyr_sh);

  /* The ball: a progressive mesh with its shadow. A closed animation
   * moves it on a spline in front of the cube. */
  mem.lpMemory = ball_x;
  mem.dSize = (DWORD)make_ball_x();
  hr = IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM2, (void **)&rm2);
  if (FAILED(hr))
    return fail("QueryInterface (IDirect3DRM2)", hr);
  hr = IDirect3DRM2_CreateProgressiveMesh(rm2, &ball);
  IDirect3DRM2_Release(rm2);
  if (FAILED(hr))
    return fail("CreateProgressiveMesh", hr);
  hr = IDirect3DRMProgressiveMesh_Load(ball, &mem, NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL);
  if (FAILED(hr))
    return fail("ProgressiveMesh::Load", hr);
  IDirect3DRMProgressiveMesh_SetQuality(ball, D3DRMRENDER_GOURAUD);
  IDirect3DRMFrame_AddVisual(ball_f, (LPDIRECT3DRMVISUAL)ball);
  IDirect3DRMFrame_SetColorRGB(ball_f, 0.3f, 0.9f, 0.4f);
  IDirect3DRMFrame_SetMaterialMode(ball_f, D3DRMMATERIAL_FROMFRAME);
  hr = IDirect3DRM_CreateShadow(rm, (LPDIRECT3DRMVISUAL)ball, dir, 0.0f, -1.79f, 0.0f, 0.0f,
                                1.0f, 0.0f, &ball_sh);
  if (FAILED(hr))
    return fail("CreateShadow", hr);
  IDirect3DRMFrame_AddVisual(ball_f, ball_sh);
  hr = IDirect3DRM_CreateAnimation(rm, &path);
  if (FAILED(hr))
    return fail("CreateAnimation", hr);
  IDirect3DRMAnimation_SetOptions(path, D3DRMANIMATION_CLOSED | D3DRMANIMATION_SPLINEPOSITION |
                                            D3DRMANIMATION_POSITION);
  IDirect3DRMAnimation_AddPositionKey(path, 0.0f, -2.5f, -0.6f, -2.5f);
  IDirect3DRMAnimation_AddPositionKey(path, 50.0f, 0.0f, 0.4f, -3.0f);
  IDirect3DRMAnimation_AddPositionKey(path, 100.0f, 2.5f, -0.6f, -2.5f);
  IDirect3DRMAnimation_AddPositionKey(path, 150.0f, 0.0f, 1.2f, -2.0f);
  IDirect3DRMAnimation_AddPositionKey(path, 200.0f, -2.5f, -0.6f, -2.5f);
  IDirect3DRMAnimation_SetFrame(path, ball_f);

  hr = IDirect3DRM_CreateViewport(rm, dev, camera, 0, 0, (DWORD)w, (DWORD)h, &vp);
  if (FAILED(hr))
    return fail("CreateViewport", hr);
  IDirect3DRMViewport_SetBack(vp, 40.0f);

  for (t = 0; !frames || t < frames; t++) {
    if (!SgfxPumpEvents(hwnd))
      break;
    if (SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    /* The path of the ball, and its detail from all the vertices to
     * the least detail and back. */
    IDirect3DRMAnimation_SetTime(path, (D3DVALUE)t);
    IDirect3DRMProgressiveMesh_SetDetail(ball, (D3DVALUE)fabs(((t % 240) - 120) / 120.0));
    hr = IDirect3DRM_Tick(rm, 1.0f);
    if (FAILED(hr))
      return fail("Tick", hr);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  IDirect3DRMViewport_Release(vp);
  IDirect3DRMAnimation_Release(path);
  IDirect3DRMShadow_Release((LPDIRECT3DRMSHADOW)ball_sh);
  IDirect3DRMShadow_Release((LPDIRECT3DRMSHADOW)pyr_sh);
  IDirect3DRMShadow_Release((LPDIRECT3DRMSHADOW)cube_sh);
  IDirect3DRMProgressiveMesh_Release(ball);
  IDirect3DRMFrame_Release(ball_f);
  IDirect3DRMLight_Release(point);
  IDirect3DRMLight_Release(dir);
  IDirect3DRMLight_Release(amb);
  IDirect3DRMMeshBuilder_Release(floor_mb);
  IDirect3DRMMeshBuilder_Release(pyr_mb);
  IDirect3DRMMeshBuilder_Release(cube_mb);
  IDirect3DRMMaterial_Release(shiny);
  IDirect3DRMTexture_Release(tex);
  IDirect3DRMFrame_Release(pf);
  IDirect3DRMFrame_Release(lf);
  IDirect3DRMFrame_Release(floor_f);
  IDirect3DRMFrame_Release(pyr);
  IDirect3DRMFrame_Release(orbit);
  IDirect3DRMFrame_Release(cube);
  IDirect3DRMFrame_Release(camera);
  IDirect3DRMFrame_Release(scene);
  IDirect3DRMDevice_Release(dev);
  IDirect3DRM_Release(rm);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("rmscene: %d frames\n", t);
  return 0;
}
