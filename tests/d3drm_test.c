/* d3drm_test.c - tests of softgfx Direct3D retained mode.
 *
 * The tests make objects through the interfaces of each version, and
 * draw small scenes to a 16-bit surface (the memory back end).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <d3drmwin.h>
#include <softgfx.h>

#include "harness.h"

/* The size of the surface of the scenes. */
#define W 64
#define H 64

/* Gives 1 when two values are near. */
static int near(D3DVALUE a, D3DVALUE b) {
  return fabs(a - b) < 1e-3;
}

/* Gives 1 when two vectors are near. */
static int vnear(const D3DVECTOR *v, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  return near(v->x, x) && near(v->y, y) && near(v->z, z);
}

/* The IID of IUnknown. */
static const GUID iid_unknown = {0x00000000, 0x0000, 0x0000,
                                 {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

/* The count of calls of the destroy callback. */
static int destroyed;

/* A destroy callback: counts the calls. */
static void CDECL on_destroy(LPDIRECT3DRMOBJECT obj, LPVOID arg) {
  (void)obj;
  CHECK(arg == (void *)&destroyed);
  destroyed++;
}

/* The count of calls of the move callback. */
static int moves;

/* A move callback of IDirect3DRMFrame3: counts the calls. */
static void CDECL on_move3(LPDIRECT3DRMFRAME3 f, LPVOID arg, D3DVALUE delta) {
  (void)f;
  (void)arg;
  CHECK(near(delta, 0.5f));
  moves++;
}

/* Tests the color, vector and quaternion functions. */
static void test_math(void) {
  D3DVECTOR a = {{1.0f}, {0.0f}, {0.0f}}, b = {{0.0f}, {1.0f}, {0.0f}}, r;
  D3DRMQUATERNION q, q2;
  D3DRMMATRIX4D m;
  D3DCOLOR c = D3DRMCreateColorRGB(1.0f, 0.5f, 0.0f);
  CHECK(c == 0xFFFF8000UL);
  CHECK(D3DRMCreateColorRGBA(0.0f, 0.0f, 1.0f, 0.0f) == 0x000000FFUL);
  CHECK(near(D3DRMColorGetRed(c), 1.0f));
  CHECK(near(D3DRMColorGetGreen(c), 128.0f / 255.0f));
  CHECK(near(D3DRMColorGetBlue(c), 0.0f));
  CHECK(near(D3DRMColorGetAlpha(c), 1.0f));
  D3DRMVectorCrossProduct(&r, &a, &b);
  CHECK(vnear(&r, 0.0f, 0.0f, 1.0f));
  CHECK(near(D3DRMVectorDotProduct(&a, &b), 0.0f));
  D3DRMVectorAdd(&r, &a, &b);
  CHECK(near(D3DRMVectorModulus(&r), (D3DVALUE)sqrt(2.0)));
  D3DRMVectorNormalize(&r);
  CHECK(near(D3DRMVectorModulus(&r), 1.0f));
  D3DRMVectorSubtract(&r, &a, &b);
  CHECK(vnear(&r, 1.0f, -1.0f, 0.0f));
  D3DRMVectorScale(&r, &a, 3.0f);
  CHECK(vnear(&r, 3.0f, 0.0f, 0.0f));
  /* A quarter turn about z takes x to y. */
  r = (D3DVECTOR){{0.0f}, {0.0f}, {1.0f}};
  D3DRMVectorRotate(&r, &a, &r, 3.14159265f / 2.0f);
  CHECK(vnear(&r, 0.0f, 1.0f, 0.0f));
  r = (D3DVECTOR){{0.0f}, {0.0f}, {1.0f}};
  D3DRMQuaternionFromRotation(&q, &r, 3.14159265f / 2.0f);
  D3DRMMatrixFromQuaternion(m, &q);
  CHECK(near(m[0][1], 1.0f) && near(m[1][0], -1.0f) && near(m[2][2], 1.0f));
  D3DRMQuaternionFromMatrix(&q2, m);
  CHECK(near(q2.s, q.s) && near(q2.v.z, q.v.z));
  D3DRMQuaternionMultiply(&q2, &q, &q);
  CHECK(near(q2.s, 0.0f) && near(q2.v.z, 1.0f));
  D3DRMQuaternionSlerp(&q2, &q, &q, 0.3f);
  CHECK(near(q2.s, q.s) && near(q2.v.z, q.v.z));
}

/* Tests the common methods of the objects and QueryInterface. */
static void test_objects(LPDIRECT3DRM rm) {
  LPDIRECT3DRM2 rm2 = NULL;
  LPDIRECT3DRM3 rm3 = NULL;
  LPDIRECT3DRMFRAME f = NULL;
  LPDIRECT3DRMFRAME3 f3 = NULL;
  LPDIRECT3DRMOBJECT obj = NULL;
  LPDIRECT3DRMVISUAL vis = NULL;
  LPDIRECT3DRMMESHBUILDER mb = NULL;
  IUnknown *unk = NULL;
  char name[32];
  DWORD size;
  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM2, (void **)&rm2) == D3DRM_OK);
  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM3, (void **)&rm3) == D3DRM_OK);
  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRMFrame, (void **)&f) == E_NOINTERFACE);
  CHECK(f == NULL);
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(f, &IID_IDirect3DRMFrame3, (void **)&f3) == D3DRM_OK);
  CHECK(IDirect3DRMFrame3_QueryInterface(f3, &IID_IDirect3DRMObject, (void **)&obj) == D3DRM_OK);
  CHECK((void *)obj == (void *)f);
  CHECK(IDirect3DRMFrame_QueryInterface(f, &IID_IDirect3DRMVisual, (void **)&vis) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(f, &iid_unknown, (void **)&unk) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddRef(f) == 6);
  CHECK(IDirect3DRMFrame_Release(f) == 5);
  /* The pointers are the IDirect3DRMFrame interface: release them
   * through it (the function sanitizer checks the type). */
  IDirect3DRMFrame_Release((LPDIRECT3DRMFRAME)(void *)unk);
  IDirect3DRMFrame_Release((LPDIRECT3DRMFRAME)(void *)vis);
  IDirect3DRMFrame_Release((LPDIRECT3DRMFRAME)(void *)obj);

  /* Names, application data and class names. */
  CHECK(IDirect3DRMFrame_SetName(f, "camera") == D3DRM_OK);
  size = 0;
  CHECK(IDirect3DRMFrame_GetName(f, &size, NULL) == D3DRM_OK && size == 7);
  size = sizeof(name);
  CHECK(IDirect3DRMFrame3_GetName(f3, &size, name) == D3DRM_OK && strcmp(name, "camera") == 0);
  size = sizeof(name);
  CHECK(IDirect3DRMFrame_GetClassName(f, &size, name) == D3DRM_OK && strcmp(name, "Frame") == 0);
  CHECK(IDirect3DRMFrame_SetAppData(f, 1234) == D3DRM_OK);
  CHECK(IDirect3DRMFrame3_GetAppData(f3) == 1234);
  CHECK(IDirect3DRM_GetNamedObject(rm, "camera", &obj) == D3DRM_OK);
  CHECK((void *)obj == (void *)f);
  IDirect3DRMFrame_Release((LPDIRECT3DRMFRAME)(void *)obj);
  CHECK(IDirect3DRM_GetNamedObject(rm, "none", &obj) == D3DRMERR_NOTFOUND);

  /* The destroy callback runs once, at the last Release. */
  CHECK(IDirect3DRM_CreateMeshBuilder(rm, &mb) == D3DRM_OK);
  destroyed = 0;
  CHECK(IDirect3DRMMeshBuilder_AddDestroyCallback(mb, on_destroy, &destroyed) == D3DRM_OK);
  IDirect3DRMMeshBuilder_AddRef(mb);
  IDirect3DRMMeshBuilder_Release(mb);
  CHECK(destroyed == 0);
  CHECK(IDirect3DRMMeshBuilder_Release(mb) == 0);
  CHECK(destroyed == 1);

  /* CreateObject makes an object of a class. */
  CHECK(IDirect3DRM3_CreateObject(rm3, &CLSID_CDirect3DRMMeshBuilder, NULL,
                                  &IID_IDirect3DRMMeshBuilder3, (void **)&unk) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder3_Release((LPDIRECT3DRMMESHBUILDER3)(void *)unk) == 0);

  IDirect3DRMFrame3_Release(f3);
  CHECK(IDirect3DRMFrame_Release(f) == 0);
  IDirect3DRM3_Release(rm3);
  IDirect3DRM2_Release(rm2);
}

/* Tests the hierarchy, the transforms and the motion of frames. */
static void test_frames(LPDIRECT3DRM rm) {
  LPDIRECT3DRMFRAME scene, a, b, p = NULL;
  LPDIRECT3DRMFRAME3 a3 = NULL;
  LPDIRECT3DRMFRAMEARRAY arr = NULL;
  D3DVECTOR v, d, u, src = {{1.0f}, {0.0f}, {0.0f}};
  D3DVALUE theta;
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &a) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, a, &b) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetParent(b, &p) == D3DRM_OK && p == a);
  IDirect3DRMFrame_Release(p);
  CHECK(IDirect3DRMFrame_GetScene(b, &p) == D3DRM_OK && p == scene);
  IDirect3DRMFrame_Release(p);
  CHECK(IDirect3DRMFrame_GetChildren(scene, &arr) == D3DRM_OK);
  CHECK(IDirect3DRMFrameArray_GetSize(arr) == 1);
  CHECK(IDirect3DRMFrameArray_GetElement(arr, 0, &p) == D3DRM_OK && p == a);
  IDirect3DRMFrame_Release(p);
  CHECK(IDirect3DRMFrameArray_GetElement(arr, 1, &p) == D3DRMERR_BADVALUE);
  CHECK(IDirect3DRMFrameArray_Release(arr) == 0);
  /* A frame cannot be a child of its child. */
  CHECK(IDirect3DRMFrame_AddChild(b, a) == D3DRMERR_BADVALUE);

  /* Positions relative to other frames. */
  CHECK(IDirect3DRMFrame_SetPosition(a, scene, 1.0f, 2.0f, 3.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(b, a, 0.0f, 0.0f, 1.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(b, scene, &v) == D3DRM_OK && vnear(&v, 1.0f, 2.0f, 4.0f));
  CHECK(IDirect3DRMFrame_GetPosition(scene, b, &v) == D3DRM_OK &&
        vnear(&v, -1.0f, -2.0f, -4.0f));
  CHECK(IDirect3DRMFrame_SetPosition(b, scene, 0.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(b, a, &v) == D3DRM_OK && vnear(&v, -1.0f, -2.0f, -3.0f));

  /* Orientation: turn a so that its z axis is the x axis of the scene. */
  CHECK(IDirect3DRMFrame_SetOrientation(a, scene, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f) ==
        D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetOrientation(a, scene, &d, &u) == D3DRM_OK);
  CHECK(vnear(&d, 1.0f, 0.0f, 0.0f) && vnear(&u, 0.0f, 1.0f, 0.0f));
  /* The z axis of a goes to the x axis of the scene: Transform. */
  src = (D3DVECTOR){{0.0f}, {0.0f}, {1.0f}};
  CHECK(IDirect3DRMFrame_Transform(a, &v, &src) == D3DRM_OK && vnear(&v, 2.0f, 2.0f, 3.0f));
  CHECK(IDirect3DRMFrame_InverseTransform(a, &d, &v) == D3DRM_OK && vnear(&d, 0.0f, 0.0f, 1.0f));

  /* LookAt turns the z axis to the target. */
  CHECK(IDirect3DRMFrame_SetPosition(b, scene, 1.0f, 2.0f, -7.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_LookAt(a, b, scene, D3DRMCONSTRAIN_Z) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetOrientation(a, scene, &d, &u) == D3DRM_OK);
  CHECK(vnear(&d, 0.0f, 0.0f, -1.0f));

  /* Motion: a velocity and a rotation, through IDirect3DRMFrame3. */
  CHECK(IDirect3DRMFrame_QueryInterface(a, &IID_IDirect3DRMFrame3, (void **)&a3) == D3DRM_OK);
  CHECK(IDirect3DRMFrame3_SetOrientation(a3, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) ==
        D3DRM_OK);
  CHECK(IDirect3DRMFrame3_SetVelocity(a3, NULL, 2.0f, 0.0f, 0.0f, FALSE) == D3DRM_OK);
  CHECK(IDirect3DRMFrame3_SetRotation(a3, NULL, 0.0f, 1.0f, 0.0f, 3.14159265f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame3_AddMoveCallback(a3, on_move3, NULL, D3DRMCALLBACK_PREORDER) ==
        D3DRM_OK);
  moves = 0;
  CHECK(IDirect3DRMFrame_Move(scene, 0.5f) == D3DRM_OK);
  CHECK(moves == 1);
  CHECK(IDirect3DRMFrame3_GetPosition(a3, NULL, &v) == D3DRM_OK && vnear(&v, 2.0f, 2.0f, 3.0f));
  CHECK(IDirect3DRMFrame3_GetOrientation(a3, NULL, &d, &u) == D3DRM_OK);
  CHECK(near(fabsf(d.x), 1.0f) && near(d.z, 0.0f));
  CHECK(IDirect3DRMFrame3_GetRotation(a3, NULL, &v, &theta) == D3DRM_OK);
  CHECK(vnear(&v, 0.0f, 1.0f, 0.0f) && near(theta, 3.14159265f));
  CHECK(IDirect3DRMFrame3_DeleteMoveCallback(a3, on_move3, NULL) == D3DRM_OK);
  IDirect3DRMFrame3_Release(a3);

  /* AddTranslation and AddScale combine with the transform. */
  CHECK(IDirect3DRMFrame_AddTranslation(b, D3DRMCOMBINE_REPLACE, 1.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddScale(b, D3DRMCOMBINE_BEFORE, 2.0f, 2.0f, 2.0f) == D3DRM_OK);
  src = (D3DVECTOR){{1.0f}, {0.0f}, {0.0f}};
  CHECK(IDirect3DRMFrame_DeleteChild(a, b) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_Transform(b, &v, &src) == D3DRM_OK && vnear(&v, 3.0f, 0.0f, 0.0f));
  CHECK(IDirect3DRMFrame_Release(b) == 0);
  IDirect3DRMFrame_Release(a);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
}

/* Makes a square from (-1, -1) to (1, 1) at z = 0 that faces -z. */
static LPDIRECT3DRMMESHBUILDER square(LPDIRECT3DRM rm) {
  static D3DVECTOR v[4] = {{{-1.0f}, {1.0f}, {0.0f}},
                           {{1.0f}, {1.0f}, {0.0f}},
                           {{1.0f}, {-1.0f}, {0.0f}},
                           {{-1.0f}, {-1.0f}, {0.0f}}};
  static DWORD data[] = {4, 0, 1, 2, 3, 0};
  LPDIRECT3DRMMESHBUILDER mb = NULL;
  CHECK(IDirect3DRM_CreateMeshBuilder(rm, &mb) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_AddFaces(mb, 4, v, 0, NULL, data, NULL) == D3DRM_OK);
  IDirect3DRMMeshBuilder_SetTextureCoordinates(mb, 0, 0.0f, 0.0f);
  IDirect3DRMMeshBuilder_SetTextureCoordinates(mb, 1, 1.0f, 0.0f);
  IDirect3DRMMeshBuilder_SetTextureCoordinates(mb, 2, 1.0f, 1.0f);
  IDirect3DRMMeshBuilder_SetTextureCoordinates(mb, 3, 0.0f, 1.0f);
  return mb;
}

/* Tests mesh builders, faces and meshes. */
static void test_meshes(LPDIRECT3DRM rm) {
  LPDIRECT3DRMMESHBUILDER mb = square(rm), mb2 = NULL;
  LPDIRECT3DRMMESHBUILDER3 mb3 = NULL;
  LPDIRECT3DRMFACEARRAY faces = NULL;
  LPDIRECT3DRMFACE face = NULL, f2 = NULL;
  LPDIRECT3DRMMESH mesh = NULL;
  D3DVECTOR verts[8], n;
  DWORD nv = 8, nn = 0, size = 0, data[16];
  D3DRMBOX box;
  D3DRMGROUPINDEX g;
  unsigned gv, gf, vpf, gdata[8] = {0};
  DWORD gsize = 8;
  D3DRMVERTEX rv[4];
  unsigned tri[3] = {0, 1, 2};

  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb) == 1);
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb) == 4);
  CHECK(IDirect3DRMMeshBuilder_GetVertices(mb, &nv, verts, &nn, NULL, &size, NULL) == D3DRM_OK);
  CHECK(nv == 4 && nn == 0 && size == 6 && vnear(&verts[2], 1.0f, -1.0f, 0.0f));
  CHECK(IDirect3DRMMeshBuilder_GetVertices(mb, NULL, NULL, NULL, NULL, &size, data) == D3DRM_OK);
  CHECK(data[0] == 4 && data[1] == 0 && data[4] == 3 && data[5] == 0);
  CHECK(IDirect3DRMMeshBuilder_GetBox(mb, &box) == D3DRM_OK);
  CHECK(vnear(&box.min, -1.0f, -1.0f, 0.0f) && vnear(&box.max, 1.0f, 1.0f, 0.0f));

  /* The face: its normal faces the camera (-z). */
  CHECK(IDirect3DRMMeshBuilder_GetFaces(mb, &faces) == D3DRM_OK);
  CHECK(IDirect3DRMFaceArray_GetSize(faces) == 1);
  CHECK(IDirect3DRMFaceArray_GetElement(faces, 0, &face) == D3DRM_OK);
  CHECK(IDirect3DRMFace_GetVertexCount(face) == 4);
  CHECK(IDirect3DRMFace_GetVertexIndex(face, 2) == 2);
  CHECK(IDirect3DRMFace_GetNormal(face, &n) == D3DRM_OK && vnear(&n, 0.0f, 0.0f, -1.0f));
  CHECK(IDirect3DRMFace_SetColorRGB(face, 0.0f, 1.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFace_GetColor(face) == 0xFF00FF00UL);
  IDirect3DRMFaceArray_Release(faces);

  /* GenerateNormals gives the face normal at each vertex. */
  CHECK(IDirect3DRMMeshBuilder_GenerateNormals(mb) == D3DRM_OK);
  nn = 4;
  CHECK(IDirect3DRMMeshBuilder_GetVertices(mb, NULL, NULL, &nn, verts, NULL, NULL) == D3DRM_OK);
  CHECK(nn == 4 && vnear(&verts[0], 0.0f, 0.0f, -1.0f));

  /* A face of its own goes into a mesh builder. */
  CHECK(IDirect3DRM_CreateFace(rm, &f2) == D3DRM_OK);
  CHECK(IDirect3DRMFace_AddVertex(f2, 0.0f, 0.0f, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFace_AddVertex(f2, 0.0f, 1.0f, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFace_AddVertex(f2, 1.0f, 0.0f, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_AddFace(mb, f2) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_AddFace(mb, f2) == D3DRMERR_FACEUSED);
  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb) == 2);
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb) == 7);
  CHECK(IDirect3DRMFace_GetVertexIndex(f2, 0) == 4);

  /* Version 3: delete the vertices of the second face. */
  CHECK(IDirect3DRMMeshBuilder_QueryInterface(mb, &IID_IDirect3DRMMeshBuilder3, (void **)&mb3) ==
        D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder3_DeleteVertices(mb3, 4, 3) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder3_GetFaceCount(mb3) == 1);
  CHECK(IDirect3DRMFace_GetVertexCount(f2) == 3);
  CHECK(IDirect3DRMFace_GetVertex(f2, 1, &n, NULL) == D3DRM_OK && vnear(&n, 0.0f, 1.0f, 5.0f));
  IDirect3DRMFace_Release(f2);
  CHECK(IDirect3DRMMeshBuilder3_Scale(mb3, 2.0f, 2.0f, 2.0f) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder3_Translate(mb3, 1.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder3_GetVertex(mb3, 0, &n) == D3DRM_OK && vnear(&n, -1.0f, 2.0f, 0.0f));

  /* A copy of a mesh builder, and a mesh of it. */
  CHECK(IDirect3DRM_CreateMeshBuilder(rm, &mb2) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_AddMeshBuilder(mb2, mb) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb2) == 1);
  CHECK(IDirect3DRMMeshBuilder_CreateMesh(mb2, &mesh) == D3DRM_OK);
  CHECK(IDirect3DRMMesh_GetGroupCount(mesh) == 1);
  CHECK(IDirect3DRMMesh_GetGroup(mesh, 0, &gv, &gf, &vpf, &gsize, NULL) == D3DRM_OK);
  CHECK(gv == 4 && gf == 1 && vpf == 0 && gsize == 5);
  CHECK(IDirect3DRMMesh_GetGroupColor(mesh, 0) == 0xFF00FF00UL);

  /* AddGroup with 3 vertices for each face. */
  CHECK(IDirect3DRMMesh_AddGroup(mesh, 3, 1, 3, tri, &g) == D3DRM_OK && g == 1);
  CHECK(IDirect3DRMMesh_AddGroup(mesh, 2, 1, 3, tri, &g) == D3DRMERR_BADVALUE);
  memset(rv, 0, sizeof(rv));
  rv[1].position.x = 5.0f;
  CHECK(IDirect3DRMMesh_SetVertices(mesh, 1, 0, 3, rv) == D3DRM_OK);
  CHECK(IDirect3DRMMesh_GetVertices(mesh, 1, 1, 1, &rv[3]) == D3DRM_OK);
  CHECK(near(rv[3].position.x, 5.0f));
  gsize = 8;
  CHECK(IDirect3DRMMesh_GetGroup(mesh, 1, &gv, &gf, &vpf, &gsize, gdata) == D3DRM_OK);
  CHECK(gv == 3 && vpf == 3 && gsize == 3 && gdata[2] == 2);
  CHECK(IDirect3DRMMesh_GetBox(mesh, &box) == D3DRM_OK && near(box.max.x, 5.0f));

  IDirect3DRMMesh_Release(mesh);
  IDirect3DRMMeshBuilder_Release(mb2);
  IDirect3DRMMeshBuilder3_Release(mb3);
  IDirect3DRMFace_Release(face);
  CHECK(IDirect3DRMMeshBuilder_Release(mb) == 0);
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

/* Clears and draws a viewport and updates its device. */
static void draw_scene(LPDIRECT3DRMVIEWPORT vp, LPDIRECT3DRMFRAME scene, LPDIRECT3DRMDEVICE dev) {
  CHECK(IDirect3DRMViewport_Clear(vp) == D3DRM_OK);
  CHECK(IDirect3DRMViewport_Render(vp, scene) == D3DRM_OK);
  CHECK(IDirect3DRMDevice_Update(dev) == D3DRM_OK);
}

/* The text of a DirectX file with a bowl: a grid of 6 x 6 vertices and
 * 25 square faces. */
static char bowl_x[4096];

/* Makes the text of bowl_x. Gives its length. */
static size_t make_bowl(void) {
  size_t n = 0;
  int i, j;
  n += (size_t)snprintf(bowl_x + n, sizeof(bowl_x) - n, "xof 0302txt 0032\nMesh Bowl {\n36;\n");
  for (j = 0; j < 6; j++)
    for (i = 0; i < 6; i++) {
      float x = -1.0f + 0.4f * (float)i, y = -1.0f + 0.4f * (float)j;
      n += (size_t)snprintf(bowl_x + n, sizeof(bowl_x) - n, "%.2f;%.2f;%.3f;%s\n", x, y,
                            0.3f * (x * x + y * y), i == 5 && j == 5 ? ";" : ",");
    }
  n += (size_t)snprintf(bowl_x + n, sizeof(bowl_x) - n, "25;\n");
  for (j = 0; j < 5; j++)
    for (i = 0; i < 5; i++) {
      int a = j * 6 + i;
      n += (size_t)snprintf(bowl_x + n, sizeof(bowl_x) - n, "4;%d,%d,%d,%d;%s\n", a + 6, a + 7,
                            a + 1, a, i == 4 && j == 4 ? ";" : ",");
    }
  n += (size_t)snprintf(bowl_x + n, sizeof(bowl_x) - n, "}\n");
  return n;
}

/* Makes a progressive mesh of the bowl. Gives NULL on an error. */
static LPDIRECT3DRMPROGRESSIVEMESH bowl_pmesh(LPDIRECT3DRM rm) {
  LPDIRECT3DRM2 rm2 = NULL;
  LPDIRECT3DRMPROGRESSIVEMESH pm = NULL;
  D3DRMLOADMEMORY mem;
  mem.lpMemory = bowl_x;
  mem.dSize = (DWORD)make_bowl();
  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM2, (void **)&rm2) == D3DRM_OK);
  if (!rm2)
    return NULL;
  CHECK(IDirect3DRM2_CreateProgressiveMesh(rm2, &pm) == D3DRM_OK);
  IDirect3DRM2_Release(rm2);
  if (pm)
    CHECK(IDirect3DRMProgressiveMesh_Load(pm, &mem, NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL) ==
          D3DRM_OK);
  return pm;
}

/* Tests progressive meshes: the levels of detail of the bowl. */
static void test_pmesh(LPDIRECT3DRM rm) {
  LPDIRECT3DRM2 rm2 = NULL;
  LPDIRECT3DRMPROGRESSIVEMESH pm = NULL, dup = NULL;
  LPDIRECT3DRMMESH mesh = NULL;
  D3DRMPMESHLOADSTATUS st;
  DWORD fmin = 0, fmax = 0, vmin = 0, vmax = 0, f = 0, v = 0, total = 0;
  D3DVALUE detail = 0.0f;
  D3DRMBOX box;
  unsigned g, gv, gf, vpf;
  DWORD size;

  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM2, (void **)&rm2) == D3DRM_OK);
  if (rm2) {
    CHECK(IDirect3DRM2_CreateProgressiveMesh(rm2, &pm) == D3DRM_OK);
    if (pm) {
      CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(pm, &f) == D3DRMERR_NOTDONEYET);
      IDirect3DRMProgressiveMesh_Release(pm);
    }
    IDirect3DRM2_Release(rm2);
  }
  pm = bowl_pmesh(rm);
  if (!pm)
    return;
  CHECK(IDirect3DRMProgressiveMesh_GetLoadStatus(pm, &st) == D3DRM_OK);
  CHECK((st.dwFlags & D3DRMPMESHSTATUS_COMPLETE) && st.dwLoadResult == D3DRM_OK);
  CHECK(IDirect3DRMProgressiveMesh_GetFaceDetailRange(pm, &fmin, &fmax) == D3DRM_OK);
  CHECK(fmax == 50 && fmin >= 1 && fmin < 50);
  CHECK(IDirect3DRMProgressiveMesh_GetVertexDetailRange(pm, &vmin, &vmax) == D3DRM_OK);
  CHECK(vmax == 36 && vmin >= 3 && vmin < 36);
  CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(pm, &f) == D3DRM_OK && f == 50);
  CHECK(IDirect3DRMProgressiveMesh_GetDetail(pm, &detail) == D3DRM_OK && near(detail, 1.0f));
  CHECK(IDirect3DRMProgressiveMesh_GetBox(pm, &box) == D3DRM_OK);
  CHECK(near(box.min.x, -1.0f) && near(box.max.y, 1.0f));

  /* The least detail. */
  CHECK(IDirect3DRMProgressiveMesh_SetDetail(pm, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(pm, &f) == D3DRM_OK && f == fmin);
  CHECK(IDirect3DRMProgressiveMesh_GetVertexDetail(pm, &v) == D3DRM_OK && v == vmin);
  CHECK(IDirect3DRMProgressiveMesh_SetDetail(pm, 2.0f) == D3DRMERR_BADVALUE);

  /* At most 20 triangles. */
  CHECK(IDirect3DRMProgressiveMesh_SetFaceDetail(pm, 20) == D3DRM_OK);
  CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(pm, &f) == D3DRM_OK && f <= 20 && f >= fmin);
  CHECK(IDirect3DRMProgressiveMesh_SetVertexDetail(pm, 30) == D3DRM_OK);
  CHECK(IDirect3DRMProgressiveMesh_GetVertexDetail(pm, &v) == D3DRM_OK && v == 30);
  CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(pm, &f) == D3DRM_OK && f < 50);

  /* A mesh of the level of detail has the same triangles. */
  CHECK(IDirect3DRMProgressiveMesh_CreateMesh(pm, &mesh) == D3DRM_OK);
  if (mesh) {
    for (g = 0; g < IDirect3DRMMesh_GetGroupCount(mesh); g++) {
      size = 0;
      CHECK(IDirect3DRMMesh_GetGroup(mesh, g, &gv, &gf, &vpf, &size, NULL) == D3DRM_OK);
      total += gf;
    }
    CHECK(total == f);
    IDirect3DRMMesh_Release(mesh);
  }

  /* A copy has its own level of detail. */
  CHECK(IDirect3DRMProgressiveMesh_Duplicate(pm, &dup) == D3DRM_OK);
  if (dup) {
    CHECK(IDirect3DRMProgressiveMesh_GetVertexDetail(dup, &v) == D3DRM_OK && v == 30);
    CHECK(IDirect3DRMProgressiveMesh_SetDetail(dup, 1.0f) == D3DRM_OK);
    CHECK(IDirect3DRMProgressiveMesh_GetVertexDetail(pm, &v) == D3DRM_OK && v == 30);
    CHECK(IDirect3DRMProgressiveMesh_Release(dup) == 0);
  }
  CHECK(IDirect3DRMProgressiveMesh_Clone(pm, NULL, &IID_IDirect3DRMProgressiveMesh,
                                         (void **)&dup) == D3DRM_OK);
  if (dup) {
    CHECK(IDirect3DRMProgressiveMesh_GetFaceDetail(dup, &v) == D3DRM_OK && v == f);
    CHECK(IDirect3DRMProgressiveMesh_Release(dup) == 0);
  }
  CHECK(IDirect3DRMProgressiveMesh_Release(pm) == 0);
}

/* The calls of the user visual callback, for each reason. */
static int uv_calls[2];
/* The value that the user visual callback gives for CANSEE. */
static int uv_see;
/* The device that the user visual callback expects. */
static LPDIRECT3DRMDEVICE uv_dev;
/* The viewport that the user visual callback expects. */
static LPDIRECT3DRMVIEWPORT uv_view;

/* A user visual callback: counts the calls and checks the arguments. */
static int CDECL on_user(LPDIRECT3DRMUSERVISUAL obj, LPVOID arg, D3DRMUSERVISUALREASON reason,
                         LPDIRECT3DRMDEVICE dev, LPDIRECT3DRMVIEWPORT view) {
  CHECK(obj != NULL && arg == (void *)uv_calls);
  CHECK(dev == uv_dev && view == uv_view);
  if (reason == D3DRMUSERVISUAL_CANSEE || reason == D3DRMUSERVISUAL_RENDER)
    uv_calls[reason]++;
  return reason == D3DRMUSERVISUAL_CANSEE ? uv_see : 1;
}

/* Tests the drawing of scenes. */
static void test_render(LPDIRECT3DRM rm, LPDIRECTDRAW dd) {
  LPDIRECTDRAWSURFACE s = NULL;
  LPDIRECT3DRMDEVICE dev = NULL;
  LPDIRECT3DRMDEVICE3 dev3 = NULL;
  LPDIRECT3DRMVIEWPORT vp = NULL;
  LPDIRECT3DRMFRAME scene = NULL, camera = NULL, obj = NULL, lf = NULL;
  LPDIRECT3DRMMESHBUILDER mb;
  LPDIRECT3DRMLIGHT amb = NULL, dir = NULL;
  LPDIRECT3DRMTEXTURE tex = NULL;
  LPDIRECT3DRMVIEWPORTARRAY vps = NULL;
  D3DRMIMAGE img;
  D3DRMVECTOR4D sv;
  D3DVECTOR wv;
  DDSURFACEDESC d;
  static uint32_t texels[2] = {0x0000FF00UL, 0x000000FFUL};

  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;
  d.dwWidth = W;
  d.dwHeight = H;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &s, NULL) == DD_OK);
  if (!s)
    return;
  CHECK(IDirect3DRM_CreateDeviceFromSurface(rm, NULL, dd, s, &dev) == D3DRM_OK);
  if (!dev)
    return;
  CHECK(IDirect3DRMDevice_GetWidth(dev) == W && IDirect3DRMDevice_GetHeight(dev) == H);
  CHECK(IDirect3DRMDevice_GetQuality(dev) == D3DRMRENDER_FLAT);
  CHECK(IDirect3DRMDevice_QueryInterface(dev, &IID_IDirect3DRMDevice3, (void **)&dev3) ==
        D3DRM_OK);

  /* The scene: a camera 5 units in front of a square. */
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &camera) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &obj) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(camera, scene, 0.0f, 0.0f, -5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetSceneBackgroundRGB(scene, 1.0f, 0.0f, 0.0f) == D3DRM_OK);
  mb = square(rm);
  CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateViewport(rm, dev, camera, 0, 0, W, H, &vp) == D3DRM_OK);
  if (!vp)
    return;
  CHECK(IDirect3DRMDevice_GetViewports(dev, &vps) == D3DRM_OK);
  CHECK(IDirect3DRMViewportArray_GetSize(vps) == 1);
  IDirect3DRMViewportArray_Release(vps);

  /* No light: the square is black on the red background. */
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, 2, 2) == 0xF800);
  CHECK(pixel(s, W / 2, H / 2) == 0x0000);
  CHECK(IDirect3DRMDevice_GetTrianglesDrawn(dev) == 2);

  /* Without light (the quality of the mesh builder): white. */
  CHECK(IDirect3DRMMeshBuilder_SetQuality(mb, D3DRMRENDER_UNLITFLAT) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0xFFFF);
  CHECK(IDirect3DRMMeshBuilder_SetQuality(mb, D3DRMRENDER_GOURAUD) == D3DRM_OK);

  /* An ambient light of one half: gray. */
  CHECK(IDirect3DRM_CreateLightRGB(rm, D3DRMLIGHT_AMBIENT, 0.5f, 0.5f, 0.5f, &amb) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddLight(scene, amb) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0x8410);

  /* A directional light along +z (the z axis of its frame) lights the
   * square fully. */
  CHECK(IDirect3DRMFrame_DeleteLight(scene, amb) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateLight(rm, D3DRMLIGHT_DIRECTIONAL, 0xFFFFFFFFUL, &dir) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &lf) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddLight(lf, dir) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0xFFFF);
  /* Turned away from the square: no light. */
  CHECK(IDirect3DRMFrame_SetOrientation(lf, scene, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f) ==
        D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0x0000);
  CHECK(IDirect3DRMFrame_SetOrientation(lf, scene, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) ==
        D3DRM_OK);

  /* The frame color with the material mode of the frame. */
  CHECK(IDirect3DRMFrame_SetColorRGB(obj, 0.0f, 0.0f, 1.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetMaterialMode(obj, D3DRMMATERIAL_FROMFRAME) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0x001F);
  CHECK(IDirect3DRMFrame_SetMaterialMode(obj, D3DRMMATERIAL_FROMMESH) == D3DRM_OK);

  /* A texture of 2 x 1 pixels: green on the left, blue on the right. */
  memset(&img, 0, sizeof(img));
  img.width = 2;
  img.height = 1;
  img.aspectx = img.aspecty = 1;
  img.depth = 32;
  img.rgb = TRUE;
  img.bytes_per_line = 8;
  img.buffer1 = texels;
  img.red_mask = 0xFF0000UL;
  img.green_mask = 0xFF00UL;
  img.blue_mask = 0xFFUL;
  CHECK(IDirect3DRM_CreateTexture(rm, &img, &tex) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_SetTexture(mb, tex) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2 - 6, H / 2) == 0x07E0);
  CHECK(pixel(s, W / 2 + 6, H / 2) == 0x001F);
  /* Changed reads the image again. */
  texels[0] = 0x00FFFFFFUL;
  CHECK(IDirect3DRMTexture_Changed(tex, TRUE, FALSE) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2 - 6, H / 2) == 0xFFFF);
  CHECK(IDirect3DRMMeshBuilder_SetTexture(mb, NULL) == D3DRM_OK);

  /* The square moves out of the view. */
  CHECK(IDirect3DRMFrame_SetPosition(obj, scene, 10.0f, 0.0f, 0.0f) == D3DRM_OK);
  draw_scene(vp, scene, dev);
  CHECK(pixel(s, W / 2, H / 2) == 0xF800);
  CHECK(IDirect3DRMFrame_SetPosition(obj, scene, 0.0f, 0.0f, 0.0f) == D3DRM_OK);

  /* Transform: the origin is at the center of the viewport. */
  wv = (D3DVECTOR){{0.0f}, {0.0f}, {0.0f}};
  CHECK(IDirect3DRMViewport_Transform(vp, &sv, &wv) == D3DRM_OK);
  CHECK(near(sv.x / sv.w, W / 2.0f) && near(sv.y / sv.w, H / 2.0f));
  CHECK(IDirect3DRMViewport_InverseTransform(vp, &wv, &sv) == D3DRM_OK);
  CHECK(vnear(&wv, 0.0f, 0.0f, 0.0f));

  /* Pick: the ray through the center hits the square at the origin. */
  {
    LPDIRECT3DRMPICKEDARRAY picks = NULL;
    LPDIRECT3DRMVISUAL vis = NULL;
    LPDIRECT3DRMFRAMEARRAY path = NULL;
    D3DRMPICKDESC pd;
    CHECK(IDirect3DRMViewport_Pick(vp, W / 2, H / 2, &picks) == D3DRM_OK);
    CHECK(picks && IDirect3DRMPickedArray_GetSize(picks) == 1);
    if (picks && IDirect3DRMPickedArray_GetSize(picks) == 1) {
      CHECK(IDirect3DRMPickedArray_GetPick(picks, 0, &vis, &path, &pd) == D3DRM_OK);
      CHECK(vis == (LPDIRECT3DRMVISUAL)mb);
      CHECK(path && IDirect3DRMFrameArray_GetSize(path) == 2);
      CHECK(vnear(&pd.vPosition, 0.0f, 0.0f, 0.0f) && pd.lGroupIdx == -1 && pd.ulFaceIdx == 0);
      CHECK(IDirect3DRMPickedArray_GetPick(picks, 1, &vis, &path, &pd) == D3DRMERR_BADVALUE);
      IDirect3DRMMeshBuilder_Release((LPDIRECT3DRMMESHBUILDER)vis);
      if (path)
        IDirect3DRMFrameArray_Release(path);
    }
    if (picks)
      CHECK(IDirect3DRMPickedArray_Release(picks) == 0);
    /* The corner of the viewport is on the background. */
    CHECK(IDirect3DRMViewport_Pick(vp, 2, 2, &picks) == D3DRM_OK);
    CHECK(picks && IDirect3DRMPickedArray_GetSize(picks) == 0);
    if (picks)
      IDirect3DRMPickedArray_Release(picks);
  }

  /* A user visual: the callback draws when CANSEE gives a value that is
   * not 0. */
  {
    LPDIRECT3DRMUSERVISUAL uv = NULL;
    uv_dev = dev;
    uv_view = vp;
    CHECK(IDirect3DRM_CreateUserVisual(rm, NULL, NULL, &uv) == D3DRMERR_BADVALUE);
    CHECK(IDirect3DRM_CreateUserVisual(rm, on_user, uv_calls, &uv) == D3DRM_OK);
    if (uv) {
      CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)uv) == D3DRM_OK);
      uv_see = 1;
      draw_scene(vp, scene, dev);
      CHECK(uv_calls[D3DRMUSERVISUAL_CANSEE] == 1 && uv_calls[D3DRMUSERVISUAL_RENDER] == 1);
      uv_see = 0;
      draw_scene(vp, scene, dev);
      CHECK(uv_calls[D3DRMUSERVISUAL_CANSEE] == 2 && uv_calls[D3DRMUSERVISUAL_RENDER] == 1);
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, (LPDIRECT3DRMVISUAL)uv) == D3DRM_OK);
      CHECK(IDirect3DRMUserVisual_Release(uv) == 0);
    }
  }

  /* A shadow of the square on the plane z = 1, from a directional light
   * along (1, 0, 1): the shadow is from x = 0 to x = 2. */
  {
    LPDIRECT3DRMVISUAL sh = NULL;
    LPDIRECT3DRMSHADOW2 sh2 = NULL;
    LPDIRECT3DRMVISUAL got = NULL;
    D3DVALUE px, py, pz, nx, ny, nz;
    DWORD opt = 9;
    int xs, ys, xb;
    CHECK(IDirect3DRMFrame_SetOrientation(lf, scene, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) ==
          D3DRM_OK);
    CHECK(IDirect3DRM_CreateShadow(rm, (LPDIRECT3DRMVISUAL)mb, dir, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                   -1.0f, &sh) == D3DRM_OK);
    if (sh) {
      CHECK(IDirect3DRMFrame_AddVisual(obj, sh) == D3DRM_OK);
      wv = (D3DVECTOR){{1.5f}, {0.0f}, {1.0f}};
      CHECK(IDirect3DRMViewport_Transform(vp, &sv, &wv) == D3DRM_OK);
      xs = (int)(sv.x / sv.w);
      ys = (int)(sv.y / sv.w);
      xb = W - 1 - xs;
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, xs, ys) == 0x0000);
      CHECK(pixel(s, xb, ys) == 0xF800);
      CHECK(IDirect3DRMShadow_QueryInterface((LPDIRECT3DRMSHADOW)sh, &IID_IDirect3DRMShadow2,
                                             (void **)&sh2) == D3DRM_OK);
      if (sh2) {
        CHECK(IDirect3DRMShadow2_GetPlane(sh2, &px, &py, &pz, &nx, &ny, &nz) == D3DRM_OK);
        CHECK(near(pz, 1.0f) && near(nz, -1.0f));
        CHECK(IDirect3DRMShadow2_GetVisual(sh2, &got) == D3DRM_OK &&
              got == (LPDIRECT3DRMVISUAL)mb);
        if (got)
          IDirect3DRMMeshBuilder_Release((LPDIRECT3DRMMESHBUILDER)got);
        CHECK(IDirect3DRMShadow2_SetOptions(sh2, 2) == D3DRMERR_BADVALUE);
        CHECK(IDirect3DRMShadow2_SetOptions(sh2, D3DRMSHADOW_TRUEALPHA) == D3DRM_OK);
        CHECK(IDirect3DRMShadow2_GetOptions(sh2, &opt) == D3DRM_OK &&
              opt == D3DRMSHADOW_TRUEALPHA);
        /* A shadow with alpha: dark red. */
        draw_scene(vp, scene, dev);
        CHECK(pixel(s, xs, ys) != 0x0000 && pixel(s, xs, ys) != 0xF800);
        IDirect3DRMShadow2_Release(sh2);
      }
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, sh) == D3DRM_OK);
      CHECK(IDirect3DRMShadow_Release((LPDIRECT3DRMSHADOW)sh) == 0);
    }
    CHECK(IDirect3DRMFrame_SetOrientation(lf, scene, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) ==
          D3DRM_OK);
  }

  /* A clipped visual of the square: the plane x = 0 keeps the right
   * half. */
  {
    LPDIRECT3DRM3 rm3 = NULL;
    LPDIRECT3DRMCLIPPEDVISUAL cv = NULL;
    D3DVECTOR cp = {{0.0f}, {0.0f}, {0.0f}}, cn = {{1.0f}, {0.0f}, {0.0f}}, gp, gn;
    DWORD id = 0, ids[2], count = 0;
    CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM3, (void **)&rm3) == D3DRM_OK);
    if (rm3) {
      CHECK(IDirect3DRM3_CreateClippedVisual(rm3, (LPDIRECT3DRMVISUAL)mb, &cv) == D3DRM_OK);
      IDirect3DRM3_Release(rm3);
    }
    if (cv) {
      CHECK(IDirect3DRMClippedVisual_AddPlane(cv, NULL, &cp, &cn, 0, &id) == D3DRM_OK && id != 0);
      CHECK(IDirect3DRMClippedVisual_GetPlaneIDs(cv, &count, NULL, 0) == D3DRM_OK && count == 1);
      count = 2;
      CHECK(IDirect3DRMClippedVisual_GetPlaneIDs(cv, &count, ids, 0) == D3DRM_OK &&
            count == 1 && ids[0] == id);
      CHECK(IDirect3DRMClippedVisual_GetPlane(cv, id, NULL, &gp, &gn, 0) == D3DRM_OK);
      CHECK(vnear(&gp, 0.0f, 0.0f, 0.0f) && vnear(&gn, 1.0f, 0.0f, 0.0f));
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)cv) == D3DRM_OK);
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, W / 2 - 6, H / 2) == 0xF800);
      CHECK(pixel(s, W / 2 + 6, H / 2) != 0xF800);
      /* Without the plane: all of the square. */
      CHECK(IDirect3DRMClippedVisual_DeletePlane(cv, id, 0) == D3DRM_OK);
      CHECK(IDirect3DRMClippedVisual_DeletePlane(cv, id, 0) == D3DRMERR_BADVALUE);
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, W / 2 - 6, H / 2) != 0xF800);
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, (LPDIRECT3DRMVISUAL)cv) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
      CHECK(IDirect3DRMClippedVisual_Release(cv) == 0);
    }
  }

  /* A background depth: the left half is nearer than the square, the
   * right half is far. */
  {
    LPDIRECTDRAWSURFACE zs = NULL, got = NULL;
    DDSURFACEDESC zd;
    int x, y;
    memset(&zd, 0, sizeof(zd));
    zd.dwSize = sizeof(zd);
    zd.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_ZBUFFERBITDEPTH;
    zd.ddsCaps.dwCaps = DDSCAPS_ZBUFFER | DDSCAPS_SYSTEMMEMORY;
    zd.dwWidth = 8;
    zd.dwHeight = 4;
    zd.dwZBufferBitDepth = 16;
    CHECK(dd->lpVtbl->CreateSurface(dd, &zd, &zs, NULL) == DD_OK);
    if (zs && zs->lpVtbl->Lock(zs, NULL, &zd, DDLOCK_WAIT, NULL) == DD_OK) {
      for (y = 0; y < 4; y++)
        for (x = 0; x < 8; x++)
          ((uint16_t *)((char *)zd.lpSurface + y * zd.lPitch))[x] = x < 4 ? 0 : 0xFFFF;
      zs->lpVtbl->Unlock(zs, NULL);
      CHECK(IDirect3DRMFrame_SetSceneBackgroundDepth(scene, zs) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_GetSceneBackgroundDepth(scene, &got) == D3DRM_OK && got == zs);
      if (got)
        got->lpVtbl->Release(got);
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, W / 2 - 6, H / 2) == 0xF800);
      CHECK(pixel(s, W / 2 + 6, H / 2) != 0xF800);
      CHECK(IDirect3DRMFrame_SetSceneBackgroundDepth(scene, NULL) == D3DRM_OK);
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, W / 2 - 6, H / 2) != 0xF800);
    }
    if (zs)
      CHECK(zs->lpVtbl->Release(zs) == 0);
  }

  /* Copies of a texture, a viewport and a device. */
  {
    static uint32_t px4[4] = {0x00FF0000UL, 0x0000FF00UL, 0x000000FFUL, 0x00FFFFFFUL};
    LPDIRECT3DRMTEXTURE t1 = NULL, t2 = NULL;
    LPDIRECT3DRMVIEWPORT vp2 = NULL;
    LPDIRECT3DRMDEVICE dev2 = NULL, vd = NULL;
    LPDIRECT3DRMFRAME cam = NULL;
    D3DRMIMAGE im, *gi;
    D3DVALUE dw = 0.0f, dh = 0.0f;
    memset(&im, 0, sizeof(im));
    im.width = 2;
    im.height = 2;
    im.aspectx = im.aspecty = 1;
    im.depth = 32;
    im.rgb = TRUE;
    im.bytes_per_line = 8;
    im.buffer1 = px4;
    im.red_mask = 0xFF0000UL;
    im.green_mask = 0xFF00UL;
    im.blue_mask = 0xFFUL;
    CHECK(IDirect3DRM_CreateTexture(rm, &im, &t1) == D3DRM_OK);
    if (t1) {
      CHECK(IDirect3DRMTexture_SetDecalSize(t1, 3.0f, 4.0f) == D3DRM_OK);
      CHECK(IDirect3DRMTexture_SetName(t1, "Tex") == D3DRM_OK);
      CHECK(IDirect3DRMTexture_Clone(t1, NULL, &IID_IDirect3DRMTexture, (void **)&t2) == D3DRM_OK);
      if (t2) {
        gi = IDirect3DRMTexture_GetImage(t2);
        CHECK(gi && gi->width == 2 && gi->height == 2 && gi->buffer1 == px4);
        CHECK(IDirect3DRMTexture_GetDecalSize(t2, &dw, &dh) == D3DRM_OK);
        CHECK(near(dw, 3.0f) && near(dh, 4.0f));
        IDirect3DRMTexture_Release(t2);
      }
      IDirect3DRMTexture_Release(t1);
    }
    CHECK(IDirect3DRMViewport_SetField(vp, 0.75f) == D3DRM_OK);
    CHECK(IDirect3DRMViewport_Clone(vp, NULL, &IID_IDirect3DRMViewport, (void **)&vp2) ==
          D3DRM_OK);
    if (vp2) {
      CHECK(near(IDirect3DRMViewport_GetField(vp2), 0.75f));
      CHECK(IDirect3DRMViewport_GetWidth(vp2) == W && IDirect3DRMViewport_GetHeight(vp2) == H);
      CHECK(IDirect3DRMViewport_GetDevice(vp2, &vd) == D3DRM_OK && vd == dev);
      if (vd)
        IDirect3DRMDevice_Release(vd);
      CHECK(IDirect3DRMViewport_GetCamera(vp2, &cam) == D3DRM_OK && cam == camera);
      if (cam)
        IDirect3DRMFrame_Release(cam);
      draw_scene(vp2, scene, dev);
      IDirect3DRMViewport_Release(vp2);
    }
    CHECK(IDirect3DRMViewport_SetField(vp, 0.5f) == D3DRM_OK);
    CHECK(IDirect3DRMDevice_SetQuality(dev, D3DRMRENDER_GOURAUD) == D3DRM_OK);
    CHECK(IDirect3DRMDevice_Clone(dev, NULL, &IID_IDirect3DRMDevice, (void **)&dev2) == D3DRM_OK);
    if (dev2) {
      CHECK(IDirect3DRMDevice_GetWidth(dev2) == W && IDirect3DRMDevice_GetHeight(dev2) == H);
      CHECK(IDirect3DRMDevice_GetQuality(dev2) == D3DRMRENDER_GOURAUD);
      CHECK(IDirect3DRMDevice_Release(dev2) == 0);
    }
    CHECK(IDirect3DRMDevice_SetQuality(dev, D3DRMRENDER_FLAT) == D3DRM_OK);
  }

  /* A progressive mesh at its least detail covers the center. */
  {
    LPDIRECT3DRMPROGRESSIVEMESH pm = bowl_pmesh(rm);
    if (pm) {
      CHECK(IDirect3DRMProgressiveMesh_SetDetail(pm, 0.5f) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)pm) == D3DRM_OK);
      draw_scene(vp, scene, dev);
      CHECK(pixel(s, W / 2, H / 2) != 0xF800);
      CHECK(pixel(s, 2, 2) == 0xF800);
      CHECK(IDirect3DRMFrame_DeleteVisual(obj, (LPDIRECT3DRMVISUAL)pm) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_AddVisual(obj, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
      CHECK(IDirect3DRMProgressiveMesh_Release(pm) == 0);
    }
  }

  /* Tick moves the frames and draws the viewports of all devices. */
  CHECK(IDirect3DRMFrame_SetVelocity(obj, scene, 0.0f, 10.0f, 0.0f, FALSE) == D3DRM_OK);
  CHECK(IDirect3DRM_Tick(rm, 1.0f) == D3DRM_OK);
  CHECK(pixel(s, W / 2, H / 2) == 0xF800);

  IDirect3DRMTexture_Release(tex);
  IDirect3DRMLight_Release(dir);
  IDirect3DRMLight_Release(amb);
  IDirect3DRMFrame_Release(lf);
  IDirect3DRMMeshBuilder_Release(mb);
  IDirect3DRMViewport_Release(vp);
  IDirect3DRMFrame_Release(obj);
  IDirect3DRMFrame_Release(camera);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
  IDirect3DRMDevice3_Release(dev3);
  CHECK(IDirect3DRMDevice_Release(dev) == 0);
  s->lpVtbl->Release(s);
}

/* A DirectX file in the text format: two materials, a mesh with
 * normals, texture coordinates and vertex colors, and two frames. */
static const char xtext[] =
    "xof 0302txt 0032\n"
    "// A comment.\n"
    "template Unknown {\n <01234567-89ab-cdef-0123-456789abcdef>\n DWORD a;\n [...]\n}\n"
    "Header { 1; 0; 1; }\n"
    "Material Red { 1.0;0.0;0.0;1.0;; 8.0; 1.0;1.0;1.0;; 0.0;0.0;0.0;; }\n"
    "Mesh Quad {\n"
    " 4;\n"
    " -1.0;-1.0;0.0;, -1.0;1.0;0.0;, 1.0;1.0;0.0;, 1.0;-1.0;0.0;;\n"
    " 2;\n"
    " 3;0,1,2;, 3;0,2,3;;\n"
    " MeshNormals { 1; 0.0;0.0;-1.0;; 2; 3;0,0,0;, 3;0,0,0;; }\n"
    " MeshTextureCoords { 4; 0.0;1.0;, 0.0;0.0;, 1.0;0.0;, 1.0;1.0;; }\n"
    " MeshMaterialList {\n"
    "  2; 2; 0, 1;;\n"
    "  { Red }\n"
    "  Material { 0.0;0.0;1.0;1.0;; 0.0; 0.0;0.0;0.0;; 0.0;0.0;0.0;;\n"
    "   TextureFilename { \"stone.bmp\"; } }\n"
    " }\n"
    "}\n"
    "Frame Top {\n"
    " FrameTransformMatrix { 1.0,0.0,0.0,0.0, 0.0,1.0,0.0,0.0, 0.0,0.0,1.0,0.0,"
    " 2.0,3.0,4.0,1.0;; }\n"
    " { Quad }\n"
    " Frame Child { Mesh Tri { 3; 0.0;0.0;0.0;, 0.0;1.0;0.0;, 1.0;0.0;0.0;; 1; 3;0,1,2;;\n"
    "  MeshVertexColors { 1; 2; 0.0;1.0;0.0;1.0;;; } } }\n"
    "}\n";

/* The file xtext in the compressed text format (tzip), made with an
 * other deflate encoder: two blocks, and the second block uses the
 * first block. */
static const unsigned char xzip[] = {
    0x78, 0x6F, 0x66, 0x20, 0x30, 0x33, 0x30, 0x32, 0x74, 0x7A, 0x69, 0x70, 0x30, 0x30, 0x33, 0x32,
    0x3E, 0x03, 0x00, 0x00, 0x97, 0x01, 0xEA, 0x00, 0x43, 0x4B, 0x65, 0x4F, 0x5D, 0x4B, 0x03, 0x31,
    0x10, 0x7C, 0xCF, 0xAF, 0xD8, 0x1F, 0x70, 0x49, 0x73, 0xB9, 0xB3, 0xB6, 0x44, 0x04, 0xB1, 0x0F,
    0xBE, 0xA8, 0xB4, 0x28, 0x3E, 0x88, 0x0F, 0x69, 0xB3, 0xA2, 0x78, 0x77, 0x91, 0xF4, 0x8A, 0x42,
    0xE9, 0x7F, 0x37, 0x73, 0x17, 0x3F, 0x8A, 0x84, 0x84, 0xDD, 0xD9, 0x99, 0xD9, 0x89, 0x98, 0x4C,
    0xE8, 0x82, 0x36, 0xA1, 0x6D, 0xB9, 0xEB, 0x95, 0xE8, 0xB9, 0x7D, 0x6F, 0x5C, 0xCF, 0x74, 0xDF,
    0xBD, 0x75, 0xE1, 0xA3, 0xA3, 0xBD, 0xA0, 0x33, 0x5D, 0x9A, 0xAA, 0x3E, 0x99, 0x9E, 0xCA, 0xD9,
    0xDC, 0xAD, 0xE5, 0xC6, 0xF3, 0xB3, 0x04, 0x24, 0x81, 0x01, 0x02, 0x72, 0x2E, 0x68, 0xF1, 0x70,
    0xBB, 0x5A, 0x90, 0xB3, 0x82, 0x1E, 0x95, 0x52, 0x4F, 0xE2, 0x20, 0xAE, 0xD8, 0x79, 0x8E, 0xB4,
    0xA7, 0xD2, 0x92, 0xB6, 0x78, 0x0F, 0xE2, 0x3A, 0xB9, 0xC7, 0x57, 0xD7, 0xD0, 0x8A, 0x3D, 0x26,
    0x4A, 0x5B, 0x9D, 0x2F, 0x6A, 0x4B, 0x33, 0x05, 0x6A, 0x6E, 0x47, 0x48, 0xFF, 0x21, 0x0D, 0x1E,
    0xBC, 0x7D, 0xA1, 0xE5, 0xCE, 0x79, 0xC4, 0xAB, 0xD3, 0x42, 0x09, 0x9E, 0xFC, 0xF6, 0x2A, 0xC6,
    0xFE, 0xB7, 0xFD, 0xDF, 0xFD, 0x70, 0x93, 0xD8, 0xA4, 0x5B, 0x59, 0x5D, 0x94, 0x85, 0x49, 0x53,
    0x54, 0xA6, 0xA8, 0x30, 0xC0, 0x9A, 0x9B, 0x10, 0x5B, 0xD7, 0x6C, 0xF3, 0x1F, 0xB2, 0x48, 0x8E,
    0xB1, 0x8C, 0x1D, 0xD8, 0xE9, 0x64, 0x1D, 0x2A, 0xE4, 0x1B, 0x94, 0x77, 0xFC, 0xD9, 0xEF, 0x22,
    0x5F, 0x86, 0x10, 0x3D, 0xF4, 0xF5, 0xA8, 0x2F, 0x87, 0x0C, 0xFA, 0x28, 0xCD, 0x71, 0x4A, 0x38,
    0x7C, 0x01, 0x97, 0x01, 0xBC, 0x00, 0x43, 0x4B, 0x5D, 0x92, 0xCD, 0x0A, 0x83, 0x30, 0x10, 0x84,
    0x5F, 0x25, 0x78, 0x96, 0xE2, 0x4F, 0x6F, 0x1E, 0x05, 0x4F, 0x3D, 0x86, 0xDE, 0x2D, 0xA4, 0x34,
    0xA0, 0x89, 0x24, 0x39, 0x08, 0xE2, 0xBB, 0x77, 0x36, 0x49, 0xD3, 0x44, 0x30, 0x62, 0xD6, 0xB8,
    0x3B, 0xF3, 0x8D, 0xBE, 0xC3, 0x0F, 0xD5, 0x43, 0x5A, 0x47, 0x4E, 0x69, 0x20, 0xAE, 0x06, 0x47,
    0x49, 0x1E, 0x7A, 0x12, 0x43, 0x1C, 0x66, 0x09, 0xEA, 0xC1, 0x72, 0x98, 0x7F, 0x7A, 0x17, 0x84,
    0xC5, 0x0E, 0xDF, 0xB3, 0x28, 0x76, 0x92, 0x8B, 0x50, 0xF3, 0x2A, 0xD0, 0xA7, 0xB2, 0x4E, 0x2B,
    0x71, 0x7B, 0xAD, 0x5B, 0x05, 0x41, 0x34, 0xE5, 0x44, 0xA2, 0x93, 0xA1, 0xB7, 0x5C, 0x6F, 0xA4,
    0xC7, 0x6F, 0xB8, 0x99, 0x95, 0x7D, 0x83, 0x12, 0x34, 0x18, 0xB9, 0x87, 0x48, 0xEB, 0x26, 0x5B,
    0x34, 0xAD, 0x6E, 0xAF, 0x85, 0xBC, 0xC8, 0x3A, 0xDC, 0x7A, 0xAC, 0x7B, 0x28, 0x06, 0x04, 0x47,
    0x88, 0xF8, 0x8C, 0x83, 0xD8, 0xF8, 0x91, 0x0B, 0xFD, 0x32, 0x3E, 0x7D, 0x6E, 0x24, 0x1E, 0xFB,
    0xD2, 0x4A, 0x9D, 0x08, 0x97, 0x6C, 0x83, 0xE9, 0x76, 0x48, 0x31, 0x93, 0x67, 0x6A, 0xF3, 0x14,
    0xC6, 0x89, 0x7D, 0xD4, 0x8B, 0x36, 0x31, 0xE2, 0x6E, 0x28, 0x7A, 0x78, 0x31, 0xDE, 0xBF, 0xB7,
    0xFF, 0x05,
};

/* The names that the texture callback received. */
static char tex_name[64];

/* A texture callback: makes a texture of one green pixel. */
static HRESULT CDECL on_texture(char *name, void *arg, LPDIRECT3DRMTEXTURE *out) {
  static uint32_t texel = 0x0000FF00UL;
  D3DRMIMAGE img;
  memset(&img, 0, sizeof(img));
  strncpy(tex_name, name, sizeof(tex_name) - 1);
  img.width = img.height = 1;
  img.aspectx = img.aspecty = 1;
  img.depth = 32;
  img.rgb = TRUE;
  img.bytes_per_line = 4;
  img.buffer1 = &texel;
  img.red_mask = 0xFF0000UL;
  img.green_mask = 0xFF00UL;
  img.blue_mask = 0xFFUL;
  return IDirect3DRM_CreateTexture((LPDIRECT3DRM)arg, &img, out);
}

/* The count of objects that the load callback received. */
static int loaded_frames, loaded_meshes;

/* A load callback: counts the frames and the mesh builders. */
static void CDECL on_load(LPDIRECT3DRMOBJECT o, REFIID iid, LPVOID arg) {
  (void)o;
  CHECK(arg == (void *)&loaded_frames);
  if (memcmp(iid, &IID_IDirect3DRMFrame, sizeof(GUID)) == 0)
    loaded_frames++;
  else if (memcmp(iid, &IID_IDirect3DRMMeshBuilder, sizeof(GUID)) == 0)
    loaded_meshes++;
}

/* Checks the mesh "Quad" of xtext in a mesh builder. */
static void check_quad(LPDIRECT3DRMMESHBUILDER mb, int textured) {
  LPDIRECT3DRMFACEARRAY faces = NULL;
  LPDIRECT3DRMFACE f = NULL;
  LPDIRECT3DRMTEXTURE t = NULL;
  LPDIRECT3DRMMATERIAL m = NULL;
  D3DVECTOR v, n;
  D3DVALUE u = 0.0f, tv = 0.0f;
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb) == 4);
  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb) == 2);
  CHECK(IDirect3DRMMeshBuilder_GetTextureCoordinates(mb, 1, &u, &tv) == D3DRM_OK);
  CHECK(near(u, 0.0f) && near(tv, 0.0f));
  CHECK(IDirect3DRMMeshBuilder_GetTextureCoordinates(mb, 3, &u, &tv) == D3DRM_OK);
  CHECK(near(u, 1.0f) && near(tv, 1.0f));
  CHECK(IDirect3DRMMeshBuilder_GetFaces(mb, &faces) == D3DRM_OK);
  if (!faces)
    return;
  CHECK(IDirect3DRMFaceArray_GetSize(faces) == 2);
  if (IDirect3DRMFaceArray_GetSize(faces) != 2) {
    IDirect3DRMFaceArray_Release(faces);
    return;
  }
  CHECK(IDirect3DRMFaceArray_GetElement(faces, 0, &f) == D3DRM_OK);
  CHECK(IDirect3DRMFace_GetColor(f) == 0xFFFF0000UL);
  CHECK(IDirect3DRMFace_GetMaterial(f, &m) == D3DRM_OK && m);
  if (m) {
    CHECK(near(IDirect3DRMMaterial_GetPower(m), 8.0f));
    IDirect3DRMMaterial_Release(m);
  }
  CHECK(IDirect3DRMFace_GetVertex(f, 2, &v, &n) == D3DRM_OK);
  CHECK(vnear(&v, 1.0f, 1.0f, 0.0f) && vnear(&n, 0.0f, 0.0f, -1.0f));
  IDirect3DRMFace_Release(f);
  CHECK(IDirect3DRMFaceArray_GetElement(faces, 1, &f) == D3DRM_OK);
  CHECK(IDirect3DRMFace_GetColor(f) == 0xFF0000FFUL);
  CHECK(IDirect3DRMFace_GetTexture(f, &t) == D3DRM_OK);
  CHECK((t != NULL) == textured);
  if (t)
    IDirect3DRMTexture_Release(t);
  IDirect3DRMFace_Release(f);
  IDirect3DRMFaceArray_Release(faces);
}

/* Tests the Load and the Save methods with DirectX files. */
static void test_xfile(LPDIRECT3DRM rm) {
  LPDIRECT3DRMMESHBUILDER mb = NULL, mb2 = NULL;
  LPDIRECT3DRMMESHBUILDER3 mb3 = NULL;
  LPDIRECT3DRMFRAME root = NULL, top = NULL, child = NULL;
  LPDIRECT3DRMFRAME2 root2 = NULL;
  LPDIRECT3DRMFRAMEARRAY kids = NULL;
  LPDIRECT3DRMVISUALARRAY vis = NULL;
  D3DRMLOADMEMORY mem;
  D3DVECTOR p;
  LPIID iids[2];
  DWORD pos = 0;
  char bad[] = "xof 0302txt 0032\nMesh { 3; 1.0;";
  char zip[] = "xof 0302bzip0032\x10\0\0\0\x05\0\x03\0CK\xff";
  int b;

  mem.lpMemory = (LPVOID)xtext;
  mem.dSize = sizeof(xtext) - 1;
  CHECK(IDirect3DRM_CreateMeshBuilder(rm, &mb) == D3DRM_OK);
  if (!mb)
    return;
  /* The first mesh of the file, with the texture of the callback. */
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, NULL, D3DRMLOAD_FROMMEMORY, on_texture, rm) ==
        D3DRM_OK);
  CHECK(strcmp(tex_name, "stone.bmp") == 0);
  check_quad(mb, 1);
  /* By name, and by position: the second mesh is in a frame. */
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, (LPVOID) "Tri",
                                    D3DRMLOAD_FROMMEMORY | D3DRMLOAD_BYNAME, NULL, NULL) ==
        D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb) == 3);
  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb) == 1);
  CHECK(IDirect3DRMMeshBuilder_GetColorSource(mb) == D3DRMCOLOR_FROMVERTEX);
  CHECK(IDirect3DRMMeshBuilder_GetVertexColor(mb, 2) == 0xFF00FF00UL);
  pos = 1;
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, &pos, D3DRMLOAD_FROMMEMORY | D3DRMLOAD_BYPOSITION,
                                    NULL, NULL) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb) == 3);
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, (LPVOID) "None",
                                    D3DRMLOAD_FROMMEMORY | D3DRMLOAD_BYNAME, NULL, NULL) ==
        D3DRMERR_NOTFOUND);
  /* Files that are not correct. */
  mem.lpMemory = bad;
  mem.dSize = sizeof(bad) - 1;
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL) ==
        D3DRMERR_BADFILE);
  mem.lpMemory = zip;
  mem.dSize = sizeof(zip) - 1;
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL) ==
        D3DRMERR_BADFILE);
  /* A compressed file. */
  mem.lpMemory = (LPVOID)xzip;
  mem.dSize = sizeof(xzip);
  CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, NULL, D3DRMLOAD_FROMMEMORY, on_texture, rm) ==
        D3DRM_OK);
  check_quad(mb, 1);
  CHECK(IDirect3DRMMeshBuilder_Load(mb, (LPVOID) "nofile.x", NULL, D3DRMLOAD_FROMFILE, NULL,
                                    NULL) == D3DRMERR_FILENOTFOUND);
  mem.lpMemory = (LPVOID)xtext;
  mem.dSize = sizeof(xtext) - 1;

  /* A frame: the frame Top, its transform, its mesh and its child. */
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &root) == D3DRM_OK);
  if (!root)
    return;
  CHECK(IDirect3DRMFrame_Load(root, &mem, NULL, D3DRMLOAD_FROMMEMORY, on_texture, rm) ==
        D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetChildren(root, &kids) == D3DRM_OK);
  CHECK(kids && IDirect3DRMFrameArray_GetSize(kids) == 1);
  if (kids) {
    CHECK(IDirect3DRMFrameArray_GetElement(kids, 0, &top) == D3DRM_OK);
    IDirect3DRMFrameArray_Release(kids);
  }
  if (top) {
    char name[16];
    DWORD size = sizeof(name);
    CHECK(IDirect3DRMFrame_GetName(top, &size, name) == D3DRM_OK && strcmp(name, "Top") == 0);
    CHECK(IDirect3DRMFrame_GetPosition(top, root, &p) == D3DRM_OK && vnear(&p, 2.0f, 3.0f, 4.0f));
    CHECK(IDirect3DRMFrame_GetVisuals(top, &vis) == D3DRM_OK);
    CHECK(vis && IDirect3DRMVisualArray_GetSize(vis) == 1);
    if (vis)
      IDirect3DRMVisualArray_Release(vis);
    CHECK(IDirect3DRMFrame_GetChildren(top, &kids) == D3DRM_OK);
    CHECK(kids && IDirect3DRMFrameArray_GetSize(kids) == 1);
    if (kids) {
      CHECK(IDirect3DRMFrameArray_GetElement(kids, 0, &child) == D3DRM_OK);
      IDirect3DRMFrameArray_Release(kids);
    }
    if (child)
      IDirect3DRMFrame_Release(child);
  }

  /* IDirect3DRM::Load gives each frame and each mesh to the callback. */
  iids[0] = (LPIID)&IID_IDirect3DRMFrame;
  iids[1] = (LPIID)&IID_IDirect3DRMMeshBuilder;
  CHECK(IDirect3DRM_Load(rm, &mem, NULL, iids, 2, D3DRMLOAD_FROMMEMORY, on_load, &loaded_frames,
                         NULL, NULL, root) == D3DRM_OK);
  CHECK(loaded_frames == 1 && loaded_meshes == 1);
  CHECK(IDirect3DRM_Load(rm, &mem, NULL, iids, 1, D3DRMLOAD_FROMMEMORY | D3DRMLOAD_FIRST,
                         on_load, &loaded_frames, NULL, NULL, NULL) == D3DRM_OK);
  CHECK(loaded_frames == 2 && loaded_meshes == 1);

  /* Save and load again, in the text format and the binary format. */
  CHECK(IDirect3DRMMeshBuilder_QueryInterface(mb, &IID_IDirect3DRMMeshBuilder3, (void **)&mb3) ==
        D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(root, &IID_IDirect3DRMFrame2, (void **)&root2) ==
        D3DRM_OK);
  for (b = 0; b < 3 && mb3 && root2 && top; b++) {
    D3DRMXOFFORMAT fmt = b == 2 ? D3DRMXOF_COMPRESSED : b ? D3DRMXOF_BINARY : D3DRMXOF_TEXT;
    LPDIRECT3DRMFRAME again = NULL;
    CHECK(IDirect3DRMMeshBuilder_Load(mb, &mem, NULL, D3DRMLOAD_FROMMEMORY, on_texture, rm) ==
          D3DRM_OK);
    CHECK(IDirect3DRMMeshBuilder3_Save(mb3, "rmtest.x", fmt, D3DRMXOFSAVE_ALL) == D3DRM_OK);
    CHECK(IDirect3DRM_CreateMeshBuilder(rm, &mb2) == D3DRM_OK);
    if (mb2) {
      CHECK(IDirect3DRMMeshBuilder_Load(mb2, (LPVOID) "rmtest.x", NULL, D3DRMLOAD_FROMFILE,
                                        on_texture, rm) == D3DRM_OK);
      check_quad(mb2, 1);
      IDirect3DRMMeshBuilder_Release(mb2);
    }
    CHECK(IDirect3DRMFrame2_Save(root2, "rmtest.x", fmt, D3DRMXOFSAVE_ALL) == D3DRM_OK);
    CHECK(IDirect3DRM_CreateFrame(rm, NULL, &again) == D3DRM_OK);
    if (again) {
      CHECK(IDirect3DRMFrame_Load(again, (LPVOID) "rmtest.x", NULL, D3DRMLOAD_FROMFILE, NULL,
                                  NULL) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_GetChildren(again, &kids) == D3DRM_OK);
      if (kids) {
        LPDIRECT3DRMFRAME r = NULL;
        CHECK(IDirect3DRMFrameArray_GetSize(kids) == 1);
        CHECK(IDirect3DRMFrameArray_GetElement(kids, 0, &r) == D3DRM_OK);
        IDirect3DRMFrameArray_Release(kids);
        /* The saved root frame has the frame Top and its loaded copy. */
        if (r) {
          CHECK(IDirect3DRMFrame_GetChildren(r, &kids) == D3DRM_OK);
          CHECK(kids && IDirect3DRMFrameArray_GetSize(kids) == 2);
          if (kids)
            IDirect3DRMFrameArray_Release(kids);
          IDirect3DRMFrame_Release(r);
        }
      }
      IDirect3DRMFrame_Release(again);
    }
  }
  remove("rmtest.x");
  if (mb3)
    IDirect3DRMMeshBuilder3_Release(mb3);
  if (root2)
    IDirect3DRMFrame2_Release(root2);
  if (top)
    IDirect3DRMFrame_Release(top);
  CHECK(IDirect3DRMFrame_Release(root) == 0);
  CHECK(IDirect3DRMMeshBuilder_Release(mb) == 0);
}

/* A DirectX file with a frame and an animation set that moves it. */
static const char xanim[] =
    "xof 0302txt 0032\n"
    "Frame Box { }\n"
    "AnimationSet Walk {\n"
    " Animation Move {\n"
    "  { Box }\n"
    "  AnimationKey { 2; 2; 0; 3; 0.0, 0.0, 0.0;;, 10; 3; 10.0, 0.0, 0.0;;; }\n"
    "  AnimationOptions { 1; 1; }\n"
    " }\n"
    "}\n";

/* The count of animation sets that the load callback received. */
static int loaded_sets;

/* A load callback: counts the frames and the animation sets. */
static void CDECL on_load_anim(LPDIRECT3DRMOBJECT o, REFIID iid, LPVOID arg) {
  (void)o;
  (void)arg;
  if (memcmp(iid, &IID_IDirect3DRMAnimationSet, sizeof(GUID)) == 0)
    loaded_sets++;
}

/* Tests animations and animation sets. */
static void test_anim(LPDIRECT3DRM rm) {
  LPDIRECT3DRMFRAME scene = NULL, f = NULL, g = NULL, box = NULL;
  LPDIRECT3DRMANIMATION a = NULL;
  LPDIRECT3DRMANIMATION2 a2 = NULL, e = NULL;
  LPDIRECT3DRMANIMATIONSET set = NULL;
  LPDIRECT3DRMANIMATIONSET2 set2 = NULL;
  LPDIRECT3DRMANIMATIONARRAY arr = NULL;
  LPDIRECT3DRMFRAMEARRAY kids = NULL;
  LPDIRECT3DRMFRAME3 f3 = NULL;
  D3DRMANIMATIONKEY keys[4];
  D3DRMQUATERNION q0, q1, qh;
  D3DVECTOR p, d1, u1, d2, u2, one = {{1.0f}, {0.0f}, {0.0f}}, axis = {{0.0f}, {1.0f}, {0.0f}};
  D3DRMLOADMEMORY mem;
  LPIID iids[2];
  DWORD n = 0;

  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &f) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &g) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateAnimation(rm, &a) == D3DRM_OK);
  if (!scene || !f || !g || !a)
    return;
  CHECK(IDirect3DRMAnimation_GetOptions(a) ==
        (D3DRMANIMATION_CLOSED | D3DRMANIMATION_LINEARPOSITION));
  CHECK(IDirect3DRMAnimation_SetOptions(a, D3DRMANIMATION_OPEN | D3DRMANIMATION_CLOSED) ==
        D3DRMERR_BADVALUE);
  CHECK(IDirect3DRMAnimation_SetFrame(a, f) == D3DRM_OK);

  /* Position keys: linear, then open (the time stops at the ends) and
   * closed (the time goes round). */
  CHECK(IDirect3DRMAnimation_AddPositionKey(a, 0.0f, 0.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_AddPositionKey(a, 10.0f, 10.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_SetTime(a, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(f, scene, &p) == D3DRM_OK && vnear(&p, 5.0f, 0.0f, 0.0f));
  CHECK(IDirect3DRMAnimation_SetTime(a, 12.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(f, scene, &p) == D3DRM_OK && vnear(&p, 2.0f, 0.0f, 0.0f));
  CHECK(IDirect3DRMAnimation_SetOptions(a, D3DRMANIMATION_OPEN | D3DRMANIMATION_LINEARPOSITION) ==
        D3DRM_OK);
  CHECK(IDirect3DRMAnimation_SetTime(a, 12.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(f, scene, &p) == D3DRM_OK && vnear(&p, 10.0f, 0.0f, 0.0f));
  /* A spline goes through the keys. */
  CHECK(IDirect3DRMAnimation_SetOptions(a, D3DRMANIMATION_OPEN | D3DRMANIMATION_SPLINEPOSITION) ==
        D3DRM_OK);
  CHECK(IDirect3DRMAnimation_SetTime(a, 10.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetPosition(f, scene, &p) == D3DRM_OK && vnear(&p, 10.0f, 0.0f, 0.0f));

  /* Rotation keys: half way is the half rotation. */
  D3DRMQuaternionFromRotation(&q0, &axis, 0.0f);
  D3DRMQuaternionFromRotation(&q1, &axis, 1.5f);
  D3DRMQuaternionFromRotation(&qh, &axis, 0.75f);
  CHECK(IDirect3DRMAnimation_AddRotateKey(a, 0.0f, &q0) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_AddRotateKey(a, 10.0f, &q1) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_SetTime(a, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(g, &IID_IDirect3DRMFrame3, (void **)&f3) == D3DRM_OK);
  if (f3) {
    LPDIRECT3DRMFRAME3 s3 = NULL;
    CHECK(IDirect3DRMFrame_QueryInterface(scene, &IID_IDirect3DRMFrame3, (void **)&s3) ==
          D3DRM_OK);
    CHECK(IDirect3DRMFrame3_SetQuaternion(f3, s3, &qh) == D3DRM_OK);
    if (s3)
      IDirect3DRMFrame3_Release(s3);
    IDirect3DRMFrame3_Release(f3);
  }
  CHECK(IDirect3DRMFrame_GetOrientation(f, scene, &d1, &u1) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_GetOrientation(g, scene, &d2, &u2) == D3DRM_OK);
  CHECK(vnear(&d1, d2.x, d2.y, d2.z) && vnear(&u1, u2.x, u2.y, u2.z));
  CHECK(!vnear(&d1, 0.0f, 0.0f, 1.0f));

  /* A scale key: the frame doubles the size. */
  CHECK(IDirect3DRMAnimation_DeleteKey(a, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_DeleteKey(a, 10.0f) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_DeleteKey(a, 10.0f) == D3DRMERR_NOSUCHKEY);
  CHECK(IDirect3DRMAnimation_AddScaleKey(a, 0.0f, 2.0f, 2.0f, 2.0f) == D3DRM_OK);
  CHECK(IDirect3DRMAnimation_AddPositionKey(a, 0.0f, 1.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetOrientation(f, scene, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) ==
        D3DRM_OK);
  CHECK(IDirect3DRMAnimation_SetTime(a, 3.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_Transform(f, &p, &one) == D3DRM_OK);
  CHECK(vnear(&p, 3.0f, 0.0f, 0.0f));

  /* The keys of IDirect3DRMAnimation2. */
  CHECK(IDirect3DRMAnimation_QueryInterface(a, &IID_IDirect3DRMAnimation2, (void **)&a2) ==
        D3DRM_OK);
  if (a2) {
    CHECK(IDirect3DRMAnimation2_GetKeys(a2, 0.0f, 100.0f, &n, NULL) == D3DRM_OK && n == 2);
    memset(keys, 0, sizeof(keys));
    keys[0].dwSize = sizeof(keys[0]);
    keys[0].dwKeyType = D3DRMANIMATION_POSITIONKEY;
    keys[0].dvTime = 4.0f;
    keys[0].dvPositionKey.x = 4.0f;
    CHECK(IDirect3DRMAnimation2_AddKey(a2, &keys[0]) == D3DRM_OK && keys[0].dwID != 0);
    keys[0].dvPositionKey.x = 8.0f;
    CHECK(IDirect3DRMAnimation2_ModifyKey(a2, &keys[0]) == D3DRM_OK);
    n = 4;
    CHECK(IDirect3DRMAnimation2_GetKeys(a2, 3.0f, 5.0f, &n, keys + 1) == D3DRM_OK && n == 1);
    CHECK(keys[1].dwKeyType == D3DRMANIMATION_POSITIONKEY && near(keys[1].dvPositionKey.x, 8.0f));
    CHECK(IDirect3DRMAnimation2_DeleteKeyByID(a2, keys[0].dwID) == D3DRM_OK);
    CHECK(IDirect3DRMAnimation2_DeleteKeyByID(a2, keys[0].dwID) == D3DRMERR_NOSUCHKEY);
    CHECK(IDirect3DRMAnimation2_GetFrame(a2, &f3) == D3DRM_OK && f3);
    if (f3)
      IDirect3DRMFrame3_Release(f3);
  }

  /* An animation set. */
  CHECK(IDirect3DRM_CreateAnimationSet(rm, &set) == D3DRM_OK);
  if (set) {
    CHECK(IDirect3DRMAnimationSet_AddAnimation(set, a) == D3DRM_OK);
    CHECK(IDirect3DRMAnimationSet_SetTime(set, 1.0f) == D3DRM_OK);
    CHECK(IDirect3DRMAnimationSet_QueryInterface(set, &IID_IDirect3DRMAnimationSet2,
                                                 (void **)&set2) == D3DRM_OK);
    if (set2) {
      CHECK(IDirect3DRMAnimationSet2_GetAnimations(set2, &arr) == D3DRM_OK);
      if (arr) {
        CHECK(IDirect3DRMAnimationArray_GetSize(arr) == 1);
        CHECK(IDirect3DRMAnimationArray_GetElement(arr, 0, &e) == D3DRM_OK && e == a2);
        if (e)
          IDirect3DRMAnimation2_Release(e);
        IDirect3DRMAnimationArray_Release(arr);
      }
      IDirect3DRMAnimationSet2_Release(set2);
    }
    CHECK(IDirect3DRMAnimationSet_DeleteAnimation(set, a) == D3DRM_OK);

    /* An animation set of a file moves the frame of the file. */
    mem.lpMemory = (LPVOID)xanim;
    mem.dSize = sizeof(xanim) - 1;
    CHECK(IDirect3DRMAnimationSet_Load(set, &mem, NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL, g) ==
          D3DRM_OK);
    CHECK(IDirect3DRMFrame_GetChildren(g, &kids) == D3DRM_OK);
    if (kids) {
      CHECK(IDirect3DRMFrameArray_GetSize(kids) == 1);
      CHECK(IDirect3DRMFrameArray_GetElement(kids, 0, &box) == D3DRM_OK);
      IDirect3DRMFrameArray_Release(kids);
    }
    CHECK(IDirect3DRMAnimationSet_SetTime(set, 5.0f) == D3DRM_OK);
    if (box) {
      CHECK(IDirect3DRMFrame_GetPosition(box, g, &p) == D3DRM_OK &&
            vnear(&p, 5.0f, 0.0f, 0.0f));
      /* The file says open: the time stops at the last key. */
      CHECK(IDirect3DRMAnimationSet_SetTime(set, 15.0f) == D3DRM_OK);
      CHECK(IDirect3DRMFrame_GetPosition(box, g, &p) == D3DRM_OK &&
            vnear(&p, 10.0f, 0.0f, 0.0f));
      IDirect3DRMFrame_Release(box);
    }
    iids[0] = (LPIID)&IID_IDirect3DRMFrame;
    iids[1] = (LPIID)&IID_IDirect3DRMAnimationSet;
    CHECK(IDirect3DRM_Load(rm, &mem, NULL, iids, 2, D3DRMLOAD_FROMMEMORY, on_load_anim, NULL,
                           NULL, NULL, scene) == D3DRM_OK);
    CHECK(loaded_sets == 1);
    CHECK(IDirect3DRMAnimationSet_Release(set) == 0);
  }
  if (a2)
    IDirect3DRMAnimation2_Release(a2);
  CHECK(IDirect3DRMAnimation_Release(a) == 0);
  IDirect3DRMFrame_Release(f);
  IDirect3DRMFrame_Release(g);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
}

/* Tests RayPick of IDirect3DRMFrame2: a mesh in front of a mesh
 * builder. */
static void test_pick(LPDIRECT3DRM rm) {
  LPDIRECT3DRMFRAME scene = NULL, fa = NULL, fb = NULL;
  LPDIRECT3DRMFRAME2 root2 = NULL;
  LPDIRECT3DRMMESHBUILDER mb = square(rm);
  LPDIRECT3DRMMESH mesh = NULL;
  LPDIRECT3DRMPICKED2ARRAY picks = NULL;
  LPDIRECT3DRMVISUAL vis = NULL;
  LPDIRECT3DRMFRAMEARRAY path = NULL;
  LPDIRECT3DRMFRAME pf = NULL;
  D3DRMPICKDESC2 pd;
  D3DRMRAY ray;
  D3DRMGROUPINDEX g;
  D3DRMVERTEX tv[3];
  unsigned tri[3] = {0, 1, 2};
  int k;

  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &fa) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &fb) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(fa, scene, 0.0f, 0.0f, 10.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(fb, scene, 0.0f, 0.0f, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(fa, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
  /* The mesh: a small triangle far away (group 0) and a large red
   * triangle (group 1). */
  CHECK(IDirect3DRM_CreateMesh(rm, &mesh) == D3DRM_OK);
  memset(tv, 0, sizeof(tv));
  for (k = 0; k < 3; k++) {
    tv[k].normal.z = -1.0f;
    tv[k].color = 0xFFFF0000UL;
  }
  tv[0].position.x = 50.0f;
  tv[1].position.x = 51.0f;
  tv[2].position.x = 50.0f;
  tv[2].position.y = 1.0f;
  CHECK(IDirect3DRMMesh_AddGroup(mesh, 3, 1, 3, tri, &g) == D3DRM_OK);
  CHECK(IDirect3DRMMesh_SetVertices(mesh, g, 0, 3, tv) == D3DRM_OK);
  tv[0].position = (D3DVECTOR){{-2.0f}, {-2.0f}, {0.0f}};
  tv[1].position = (D3DVECTOR){{-2.0f}, {4.0f}, {0.0f}};
  tv[2].position = (D3DVECTOR){{4.0f}, {-2.0f}, {0.0f}};
  CHECK(IDirect3DRMMesh_AddGroup(mesh, 3, 1, 3, tri, &g) == D3DRM_OK && g == 1);
  CHECK(IDirect3DRMMesh_SetVertices(mesh, g, 0, 3, tv) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(fb, (LPDIRECT3DRMVISUAL)mesh) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(scene, &IID_IDirect3DRMFrame2, (void **)&root2) ==
        D3DRM_OK);
  if (!root2)
    return;

  /* A ray along +z (the length of the direction is not 1): the mesh
   * first, then the mesh builder. */
  ray.dvPos = (D3DVECTOR){{0.25f}, {0.25f}, {-10.0f}};
  ray.dvDir = (D3DVECTOR){{0.0f}, {0.0f}, {2.0f}};
  CHECK(IDirect3DRMFrame2_RayPick(root2, NULL, &ray,
                                  D3DRMRAYPICK_INTERPOLATEUV | D3DRMRAYPICK_INTERPOLATECOLOR |
                                      D3DRMRAYPICK_INTERPOLATENORMAL,
                                  &picks) == D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 2);
  if (picks && IDirect3DRMPicked2Array_GetSize(picks) == 2) {
    CHECK(IDirect3DRMPicked2Array_GetPick(picks, 0, &vis, &path, &pd) == D3DRM_OK);
    CHECK(vis == (LPDIRECT3DRMVISUAL)mesh);
    CHECK(pd.lGroupIdx == 1 && pd.ulFaceIdx == 0 && pd.dcColor == 0xFFFF0000UL);
    CHECK(vnear(&pd.dvPosition, 0.25f, 0.25f, 5.0f));
    CHECK(vnear(&pd.dvNormal, 0.0f, 0.0f, -1.0f));
    CHECK(path && IDirect3DRMFrameArray_GetSize(path) == 2);
    if (path) {
      CHECK(IDirect3DRMFrameArray_GetElement(path, 1, &pf) == D3DRM_OK && pf == fb);
      if (pf)
        IDirect3DRMFrame_Release(pf);
      IDirect3DRMFrameArray_Release(path);
    }
    IDirect3DRMMesh_Release((LPDIRECT3DRMMESH)vis);
    CHECK(IDirect3DRMPicked2Array_GetPick(picks, 1, &vis, NULL, &pd) == D3DRM_OK);
    CHECK(vis == (LPDIRECT3DRMVISUAL)mb);
    CHECK(pd.lGroupIdx == -1 && pd.ulFaceIdx == 0);
    CHECK(vnear(&pd.dvPosition, 0.25f, 0.25f, 10.0f));
    CHECK(near(pd.tu, 0.625f) && near(pd.tv, 0.375f));
    CHECK(vnear(&pd.dvNormal, 0.0f, 0.0f, -1.0f));
    IDirect3DRMMeshBuilder_Release((LPDIRECT3DRMMESHBUILDER)vis);
  }
  if (picks)
    CHECK(IDirect3DRMPicked2Array_Release(picks) == 0);

  /* Only the nearest visual. */
  CHECK(IDirect3DRMFrame2_RayPick(root2, NULL, &ray, D3DRMRAYPICK_IGNOREFURTHERPRIMITIVES,
                                  &picks) == D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 1);
  if (picks)
    IDirect3DRMPicked2Array_Release(picks);

  /* The boxes: the ray misses the triangle of the mesh but not its box. */
  ray.dvPos = (D3DVECTOR){{3.0f}, {3.0f}, {-10.0f}};
  CHECK(IDirect3DRMFrame2_RayPick(root2, NULL, &ray, 0, &picks) == D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 0);
  if (picks)
    IDirect3DRMPicked2Array_Release(picks);
  CHECK(IDirect3DRMFrame2_RayPick(root2, NULL, &ray, D3DRMRAYPICK_ONLYBOUNDINGBOXES, &picks) ==
        D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 1);
  if (picks && IDirect3DRMPicked2Array_GetSize(picks) == 1) {
    CHECK(IDirect3DRMPicked2Array_GetPick(picks, 0, &vis, NULL, &pd) == D3DRM_OK);
    CHECK(vis == (LPDIRECT3DRMVISUAL)mesh && vnear(&pd.dvPosition, 3.0f, 3.0f, 5.0f));
    IDirect3DRMMesh_Release((LPDIRECT3DRMMESH)vis);
  }
  if (picks)
    IDirect3DRMPicked2Array_Release(picks);

  /* A ray in the coordinates of a reference frame: from 1 unit in front
   * of the mesh builder. The mesh is behind the start of the ray. */
  ray.dvPos = (D3DVECTOR){{0.5f}, {0.0f}, {-1.0f}};
  ray.dvDir = (D3DVECTOR){{0.0f}, {0.0f}, {1.0f}};
  CHECK(IDirect3DRMFrame2_RayPick(root2, fa, &ray, 0, &picks) == D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 1);
  if (picks && IDirect3DRMPicked2Array_GetSize(picks) == 1) {
    CHECK(IDirect3DRMPicked2Array_GetPick(picks, 0, NULL, NULL, &pd) == D3DRM_OK);
    CHECK(vnear(&pd.dvPosition, 0.5f, 0.0f, 10.0f));
  }
  if (picks)
    IDirect3DRMPicked2Array_Release(picks);

  /* A frame without PICKENABLE is not picked. */
  {
    LPDIRECT3DRMFRAME3 fa3 = NULL;
    CHECK(IDirect3DRMFrame_QueryInterface(fa, &IID_IDirect3DRMFrame3, (void **)&fa3) == D3DRM_OK);
    if (fa3) {
      CHECK(IDirect3DRMFrame3_SetTraversalOptions(fa3, D3DRMFRAME_RENDERENABLE) == D3DRM_OK);
      IDirect3DRMFrame3_Release(fa3);
    }
  }
  CHECK(IDirect3DRMFrame2_RayPick(root2, fa, &ray, 0, &picks) == D3DRM_OK);
  CHECK(picks && IDirect3DRMPicked2Array_GetSize(picks) == 0);
  if (picks)
    IDirect3DRMPicked2Array_Release(picks);
  ray.dvDir = (D3DVECTOR){{0.0f}, {0.0f}, {0.0f}};
  CHECK(IDirect3DRMFrame2_RayPick(root2, NULL, &ray, 0, &picks) == D3DRMERR_BADVALUE);

  IDirect3DRMFrame2_Release(root2);
  IDirect3DRMMesh_Release(mesh);
  IDirect3DRMMeshBuilder_Release(mb);
  IDirect3DRMFrame_Release(fa);
  IDirect3DRMFrame_Release(fb);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
}

/* Gives the count of picks of a ray along +z from (x, y, -10) through a
 * frame. Puts the visual and the z position of the nearest pick in
 * *vis and *z. */
static DWORD pick_z(LPDIRECT3DRMFRAME2 root, D3DVALUE x, D3DVALUE y, DWORD flags,
                    LPDIRECT3DRMVISUAL *vis, D3DVALUE *z) {
  LPDIRECT3DRMPICKED2ARRAY picks = NULL;
  D3DRMPICKDESC2 pd;
  D3DRMRAY ray;
  DWORD n = 0;
  *vis = NULL;
  *z = -1000.0f;
  ray.dvPos = (D3DVECTOR){{x}, {y}, {-10.0f}};
  ray.dvDir = (D3DVECTOR){{0.0f}, {0.0f}, {1.0f}};
  CHECK(IDirect3DRMFrame2_RayPick(root, NULL, &ray, flags, &picks) == D3DRM_OK);
  if (!picks)
    return 0;
  n = IDirect3DRMPicked2Array_GetSize(picks);
  if (n > 0 && IDirect3DRMPicked2Array_GetPick(picks, 0, vis, NULL, &pd) == D3DRM_OK)
    *z = pd.dvPosition.z;
  IDirect3DRMPicked2Array_Release(picks);
  return n;
}

/* Tests the picks of progressive meshes and clipped visuals, and the
 * copy of a clipped visual. */
static void test_pick2(LPDIRECT3DRM rm) {
  LPDIRECT3DRM3 rm3 = NULL;
  LPDIRECT3DRMFRAME scene = NULL, fp = NULL, fc = NULL;
  LPDIRECT3DRMFRAME2 root2 = NULL;
  LPDIRECT3DRMPROGRESSIVEMESH pm = bowl_pmesh(rm);
  LPDIRECT3DRMMESHBUILDER mb = square(rm);
  LPDIRECT3DRMCLIPPEDVISUAL cv = NULL, cv2 = NULL;
  LPDIRECT3DRMVISUAL vis = NULL;
  D3DVECTOR cp = {{0.0f}, {0.0f}, {0.0f}}, cn = {{1.0f}, {0.0f}, {0.0f}}, gp, gn;
  DWORD id = 0, count = 0;
  D3DVALUE z = 0.0f;

  CHECK(IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM3, (void **)&rm3) == D3DRM_OK);
  if (rm3) {
    CHECK(IDirect3DRM3_CreateClippedVisual(rm3, (LPDIRECT3DRMVISUAL)mb, &cv) == D3DRM_OK);
    IDirect3DRM3_Release(rm3);
  }
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &fp) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &fc) == D3DRM_OK);
  if (!pm || !cv || !scene || !fp || !fc)
    return;
  /* The bowl at the origin, the clipped square at z = 5. The plane
   * keeps the half with x >= 0 (world coordinates). */
  CHECK(IDirect3DRMClippedVisual_AddPlane(cv, NULL, &cp, &cn, 0, &id) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(fc, scene, 0.0f, 0.0f, 5.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(fp, (LPDIRECT3DRMVISUAL)pm) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(fc, (LPDIRECT3DRMVISUAL)cv) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_QueryInterface(scene, &IID_IDirect3DRMFrame2, (void **)&root2) ==
        D3DRM_OK);
  if (!root2)
    return;

  /* The bowl first, then the kept half of the square. */
  CHECK(pick_z(root2, 0.1f, 0.1f, 0, &vis, &z) == 2);
  CHECK(vis == (LPDIRECT3DRMVISUAL)pm && z > -0.01f && z < 0.1f);
  if (vis)
    IDirect3DRMProgressiveMesh_Release((LPDIRECT3DRMPROGRESSIVEMESH)vis);
  /* The plane removes the other half of the square. */
  CHECK(pick_z(root2, -0.5f, 0.1f, 0, &vis, &z) == 1);
  if (vis)
    IDirect3DRMProgressiveMesh_Release((LPDIRECT3DRMPROGRESSIVEMESH)vis);
  CHECK(pick_z(root2, -0.5f, 0.1f, D3DRMRAYPICK_ONLYBOUNDINGBOXES, &vis, &z) == 1);
  if (vis)
    IDirect3DRMProgressiveMesh_Release((LPDIRECT3DRMPROGRESSIVEMESH)vis);
  /* Out of the bowl: only the square, as the visual of the clipped
   * visual. */
  CHECK(IDirect3DRMFrame_DeleteVisual(fp, (LPDIRECT3DRMVISUAL)pm) == D3DRM_OK);
  CHECK(pick_z(root2, 0.5f, 0.5f, 0, &vis, &z) == 1);
  CHECK(vis == (LPDIRECT3DRMVISUAL)mb && near(z, 5.0f));
  if (vis)
    IDirect3DRMMeshBuilder_Release((LPDIRECT3DRMMESHBUILDER)vis);
  /* The least detail of the bowl is also picked. */
  CHECK(IDirect3DRMProgressiveMesh_SetDetail(pm, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(fp, (LPDIRECT3DRMVISUAL)pm) == D3DRM_OK);
  CHECK(pick_z(root2, 0.0f, 0.0f, 0, &vis, &z) >= 1);
  CHECK(vis == (LPDIRECT3DRMVISUAL)pm);
  if (vis)
    IDirect3DRMProgressiveMesh_Release((LPDIRECT3DRMPROGRESSIVEMESH)vis);

  /* A copy of the clipped visual has the planes. */
  CHECK(IDirect3DRMClippedVisual_Clone(cv, NULL, &IID_IDirect3DRMClippedVisual, (void **)&cv2) ==
        D3DRM_OK);
  if (cv2) {
    CHECK(IDirect3DRMClippedVisual_GetPlaneIDs(cv2, &count, NULL, 0) == D3DRM_OK && count == 1);
    CHECK(IDirect3DRMClippedVisual_GetPlane(cv2, id, NULL, &gp, &gn, 0) == D3DRM_OK);
    CHECK(vnear(&gp, 0.0f, 0.0f, 0.0f) && vnear(&gn, 1.0f, 0.0f, 0.0f));
    CHECK(IDirect3DRMClippedVisual_DeletePlane(cv2, id, 0) == D3DRM_OK);
    count = 0;
    CHECK(IDirect3DRMClippedVisual_GetPlaneIDs(cv, &count, NULL, 0) == D3DRM_OK && count == 1);
    CHECK(IDirect3DRMClippedVisual_Release(cv2) == 0);
  }

  IDirect3DRMFrame2_Release(root2);
  IDirect3DRMFrame_Release(fp);
  IDirect3DRMFrame_Release(fc);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
  IDirect3DRMClippedVisual_Release(cv);
  IDirect3DRMProgressiveMesh_Release(pm);
  IDirect3DRMMeshBuilder_Release(mb);
}

/* Tests Clone of mesh builders, faces, meshes, frames and materials. */
static void test_clone(LPDIRECT3DRM rm) {
  LPDIRECT3DRMMESHBUILDER mb = square(rm), mb2 = NULL;
  LPDIRECT3DRMFACEARRAY faces = NULL;
  LPDIRECT3DRMFACE face = NULL, face2 = NULL;
  LPDIRECT3DRMMESH mesh = NULL, mesh2 = NULL;
  LPDIRECT3DRMFRAME scene = NULL, child = NULL, scene2 = NULL, c2 = NULL;
  LPDIRECT3DRMFRAMEARRAY kids = NULL;
  LPDIRECT3DRMVISUALARRAY vis = NULL;
  LPDIRECT3DRMVISUAL v = NULL;
  LPDIRECT3DRMMATERIAL mat = NULL, mat2 = NULL;
  D3DRMBOX box;
  D3DVECTOR p, n;
  D3DVALUE u = 0.0f, tv = 0.0f;
  char name[16];
  DWORD size = sizeof(name);

  /* A mesh builder: the copy has its own vertices and faces. */
  CHECK(IDirect3DRMMeshBuilder_SetName(mb, "Square") == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_Clone(mb, (LPUNKNOWN)mb, &IID_IDirect3DRMMeshBuilder,
                                     (void **)&mb2) == CLASS_E_NOAGGREGATION);
  CHECK(IDirect3DRMMeshBuilder_Clone(mb, NULL, &IID_IDirect3DRMMeshBuilder, (void **)&mb2) ==
        D3DRM_OK);
  CHECK(mb2 && mb2 != mb);
  if (!mb2)
    return;
  CHECK(IDirect3DRMMeshBuilder_GetName(mb2, &size, name) == D3DRM_OK && strcmp(name, "Square") == 0);
  CHECK(IDirect3DRMMeshBuilder_GetVertexCount(mb2) == 4);
  CHECK(IDirect3DRMMeshBuilder_GetFaceCount(mb2) == 1);
  CHECK(IDirect3DRMMeshBuilder_GetTextureCoordinates(mb2, 2, &u, &tv) == D3DRM_OK);
  CHECK(near(u, 1.0f) && near(tv, 1.0f));
  CHECK(IDirect3DRMMeshBuilder_Scale(mb2, 2.0f, 2.0f, 2.0f) == D3DRM_OK);
  CHECK(IDirect3DRMMeshBuilder_GetBox(mb, &box) == D3DRM_OK && near(box.max.x, 1.0f));
  CHECK(IDirect3DRMMeshBuilder_GetBox(mb2, &box) == D3DRM_OK && near(box.max.x, 2.0f));

  /* A face of a mesh builder: the copy keeps its own vertices. */
  CHECK(IDirect3DRMMeshBuilder_GetFaces(mb, &faces) == D3DRM_OK);
  if (faces) {
    CHECK(IDirect3DRMFaceArray_GetElement(faces, 0, &face) == D3DRM_OK);
    IDirect3DRMFaceArray_Release(faces);
  }
  if (face) {
    CHECK(IDirect3DRMFace_Clone(face, NULL, &IID_IDirect3DRMFace, (void **)&face2) == D3DRM_OK);
    if (face2) {
      CHECK(IDirect3DRMFace_GetVertexCount(face2) == 4);
      CHECK(IDirect3DRMFace_GetVertex(face2, 1, &p, &n) == D3DRM_OK);
      CHECK(vnear(&p, 1.0f, 1.0f, 0.0f));
      CHECK(IDirect3DRMFace_Release(face2) == 0);
    }
    IDirect3DRMFace_Release(face);
  }

  /* A mesh made from the mesh builder. */
  CHECK(IDirect3DRMMeshBuilder_CreateMesh(mb, &mesh) == D3DRM_OK);
  if (mesh) {
    CHECK(IDirect3DRMMesh_Clone(mesh, NULL, &IID_IDirect3DRMMesh, (void **)&mesh2) == D3DRM_OK);
    CHECK(mesh2 && IDirect3DRMMesh_GetGroupCount(mesh2) == IDirect3DRMMesh_GetGroupCount(mesh));
    if (mesh2)
      CHECK(IDirect3DRMMesh_Release(mesh2) == 0);
    IDirect3DRMMesh_Release(mesh);
  }

  /* A frame: the copy has copies of the child frames, and the same
   * visuals. */
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &scene) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, scene, &child) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(child, scene, 1.0f, 2.0f, 3.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_AddVisual(child, (LPDIRECT3DRMVISUAL)mb) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_Clone(scene, NULL, &IID_IDirect3DRMFrame, (void **)&scene2) == D3DRM_OK);
  if (scene2) {
    CHECK(IDirect3DRMFrame_GetChildren(scene2, &kids) == D3DRM_OK);
    CHECK(kids && IDirect3DRMFrameArray_GetSize(kids) == 1);
    if (kids && IDirect3DRMFrameArray_GetSize(kids) == 1) {
      CHECK(IDirect3DRMFrameArray_GetElement(kids, 0, &c2) == D3DRM_OK);
      CHECK(c2 && c2 != child);
      if (c2) {
        CHECK(IDirect3DRMFrame_GetPosition(c2, scene2, &p) == D3DRM_OK);
        CHECK(vnear(&p, 1.0f, 2.0f, 3.0f));
        CHECK(IDirect3DRMFrame_GetVisuals(c2, &vis) == D3DRM_OK);
        if (vis) {
          CHECK(IDirect3DRMVisualArray_GetElement(vis, 0, &v) == D3DRM_OK);
          CHECK(v == (LPDIRECT3DRMVISUAL)mb);
          if (v)
            IDirect3DRMMeshBuilder_Release((LPDIRECT3DRMMESHBUILDER)v);
          IDirect3DRMVisualArray_Release(vis);
        }
        IDirect3DRMFrame_Release(c2);
      }
    }
    if (kids)
      IDirect3DRMFrameArray_Release(kids);
    CHECK(IDirect3DRMFrame_Release(scene2) == 0);
  }

  /* A material. */
  CHECK(IDirect3DRM_CreateMaterial(rm, 5.0f, &mat) == D3DRM_OK);
  if (mat) {
    CHECK(IDirect3DRMMaterial_Clone(mat, NULL, &IID_IDirect3DRMMaterial, (void **)&mat2) ==
          D3DRM_OK);
    CHECK(mat2 && near(IDirect3DRMMaterial_GetPower(mat2), 5.0f));
    if (mat2)
      IDirect3DRMMaterial_Release(mat2);
    IDirect3DRMMaterial_Release(mat);
  }

  IDirect3DRMFrame_Release(child);
  CHECK(IDirect3DRMFrame_Release(scene) == 0);
  CHECK(IDirect3DRMMeshBuilder_Release(mb2) == 0);
  CHECK(IDirect3DRMMeshBuilder_Release(mb) == 0);
}

/* Runs all retained mode tests and prints PASS d3drm when they pass. */
/* Makes an interpolator of a class. Gives NULL on an error. */
static LPDIRECT3DRMINTERPOLATOR make_ik(LPDIRECT3DRM rm, REFCLSID clsid) {
  LPDIRECT3DRM3 rm3 = NULL;
  LPDIRECT3DRMINTERPOLATOR ik = NULL;
  if (IDirect3DRM_QueryInterface(rm, &IID_IDirect3DRM3, (void **)&rm3) != D3DRM_OK)
    return NULL;
  CHECK(IDirect3DRM3_CreateObject(rm3, clsid, NULL, &IID_IDirect3DRMInterpolator, (void **)&ik) ==
        D3DRM_OK);
  IDirect3DRM3_Release(rm3);
  return ik;
}

/* Gives the x position of a frame, relative to its parent. */
static D3DVALUE frame_x(LPDIRECT3DRMFRAME f) {
  D3DVECTOR p;
  p.x = -1000.0f;
  IDirect3DRMFrame_GetPosition(f, NULL, &p);
  return p.x;
}

/* Tests the interpolators: keys, key chains, the interpolation options,
 * nested interpolators and the copies. */
static void test_interp(LPDIRECT3DRM rm) {
  LPDIRECT3DRMINTERPOLATOR ik, outer, lik, mik, cik = NULL;
  LPDIRECT3DRMFRAME kf = NULL, frame = NULL, frame2 = NULL;
  LPDIRECT3DRMLIGHT kl = NULL, light = NULL;
  LPDIRECT3DRMMATERIAL km = NULL, mat = NULL;
  LPDIRECT3DRMOBJECTARRAY arr = NULL;
  LPDIRECT3DRMOBJECT obj = NULL;
  char name[40];
  DWORD size = sizeof(name);

  ik = make_ik(rm, &CLSID_CDirect3DRMFrameInterpolator);
  if (!ik)
    return;
  CHECK(IDirect3DRMInterpolator_GetClassName(ik, &size, name) == D3DRM_OK &&
        strcmp(name, "FrameInterpolator") == 0);
  CHECK(IDirect3DRMInterpolator_QueryInterface(ik, &IID_IDirect3DRMLight, (void **)&kl) ==
        E_NOINTERFACE);
  CHECK(IDirect3DRMInterpolator_QueryInterface(ik, &IID_IDirect3DRMFrame, (void **)&kf) ==
        D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &frame) == D3DRM_OK);
  CHECK(IDirect3DRM_CreateFrame(rm, NULL, &frame2) == D3DRM_OK);
  if (!kf || !frame || !frame2)
    return;

  /* Keys: SetIndex, then a call of the object interface. */
  CHECK(IDirect3DRMInterpolator_SetIndex(ik, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(kf, NULL, 0.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMInterpolator_SetIndex(ik, 10.0f) == D3DRM_OK);
  CHECK(near(IDirect3DRMInterpolator_GetIndex(ik), 10.0f));
  CHECK(IDirect3DRMFrame_SetPosition(kf, NULL, 10.0f, 0.0f, 0.0f) == D3DRM_OK);
  CHECK(IDirect3DRMInterpolator_SetIndex(ik, 20.0f) == D3DRM_OK);
  CHECK(IDirect3DRMFrame_SetPosition(kf, NULL, 20.0f, 0.0f, 0.0f) == D3DRM_OK);
  /* A method that does not make keys. */
  CHECK(IDirect3DRMFrame_AddChild(kf, frame2) == D3DRMERR_BADOBJECT);
  /* The frame is the only attached object kind. */
  CHECK(IDirect3DRM_CreateLightRGB(rm, D3DRMLIGHT_POINT, 1.0f, 1.0f, 1.0f, &light) == D3DRM_OK);
  CHECK(IDirect3DRMInterpolator_AttachObject(ik, (LPDIRECT3DRMOBJECT)light) == D3DRMERR_BADOBJECT);
  CHECK(IDirect3DRMInterpolator_AttachObject(ik, (LPDIRECT3DRMOBJECT)frame) == D3DRM_OK);
  CHECK(IDirect3DRMInterpolator_GetAttachedObjects(ik, &arr) == D3DRM_OK);
  if (arr) {
    CHECK(IDirect3DRMObjectArray_GetSize(arr) == 1);
    CHECK(IDirect3DRMObjectArray_GetElement(arr, 0, &obj) == D3DRM_OK && obj);
    if (obj)
      IDirect3DRMFrame_Release((LPDIRECT3DRMFRAME)obj);
    IDirect3DRMObjectArray_Release(arr);
  }

  /* Linear (the default), and open: the ends keep their values. */
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 5.0f, NULL, 0) == D3DRM_OK);
  CHECK(near(frame_x(frame), 5.0f));
  CHECK(near(IDirect3DRMInterpolator_GetIndex(ik), 20.0f));
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 25.0f, NULL, D3DRMINTERPOLATION_OPEN) == D3DRM_OK);
  CHECK(near(frame_x(frame), 20.0f));
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, -5.0f, NULL, 0) == D3DRM_OK);
  CHECK(near(frame_x(frame), 0.0f));
  /* Nearest. */
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 4.0f, NULL, D3DRMINTERPOLATION_NEAREST) ==
        D3DRM_OK);
  CHECK(near(frame_x(frame), 0.0f));
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 6.0f, NULL, D3DRMINTERPOLATION_NEAREST) ==
        D3DRM_OK);
  CHECK(near(frame_x(frame), 10.0f));
  /* Closed: the key at the end of the span is not used. */
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 15.0f, NULL, D3DRMINTERPOLATION_CLOSED) ==
        D3DRM_OK);
  CHECK(near(frame_x(frame), 5.0f));
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 25.0f, NULL, D3DRMINTERPOLATION_CLOSED) ==
        D3DRM_OK);
  CHECK(near(frame_x(frame), 5.0f));
  /* Spline: a B-spline of the keys. */
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 10.0f, NULL, D3DRMINTERPOLATION_SPLINE) ==
        D3DRM_OK);
  CHECK(near(frame_x(frame), 10.0f));
  /* An object in the call: only that object moves. */
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 2.0f, (LPDIRECT3DRMOBJECT)frame2, 0) == D3DRM_OK);
  CHECK(near(frame_x(frame2), 2.0f) && near(frame_x(frame), 10.0f));
  CHECK(IDirect3DRMInterpolator_Interpolate(ik, 2.0f, (LPDIRECT3DRMOBJECT)light, 0) ==
        D3DRMERR_BADOBJECT);

  /* A copy has the keys, but no attached objects. */
  CHECK(IDirect3DRMInterpolator_Clone(ik, NULL, &IID_IDirect3DRMInterpolator, (void **)&cik) ==
        D3DRM_OK);
  if (cik) {
    CHECK(IDirect3DRMInterpolator_GetAttachedObjects(cik, &arr) == D3DRM_OK);
    if (arr) {
      CHECK(IDirect3DRMObjectArray_GetSize(arr) == 0);
      IDirect3DRMObjectArray_Release(arr);
    }
    CHECK(IDirect3DRMInterpolator_Interpolate(cik, 7.0f, (LPDIRECT3DRMOBJECT)frame2, 0) ==
          D3DRM_OK);
    CHECK(near(frame_x(frame2), 7.0f));
    IDirect3DRMInterpolator_Release(cik);
  }

  /* An interpolator in an interpolator. No cycles. */
  outer = make_ik(rm, &CLSID_CDirect3DRMFrameInterpolator);
  if (outer) {
    CHECK(IDirect3DRMInterpolator_AttachObject(outer, (LPDIRECT3DRMOBJECT)ik) == D3DRM_OK);
    CHECK(IDirect3DRMInterpolator_AttachObject(ik, (LPDIRECT3DRMOBJECT)outer) ==
          D3DRMERR_BADOBJECT);
    CHECK(IDirect3DRMInterpolator_SetIndex(outer, 3.0f) == D3DRM_OK);
    CHECK(near(IDirect3DRMInterpolator_GetIndex(ik), 3.0f));
    CHECK(IDirect3DRMInterpolator_Interpolate(outer, 12.0f, NULL, 0) == D3DRM_OK);
    CHECK(near(frame_x(frame), 12.0f));
    CHECK(IDirect3DRMInterpolator_DetachObject(outer, (LPDIRECT3DRMOBJECT)ik) == D3DRM_OK);
    CHECK(IDirect3DRMInterpolator_DetachObject(outer, (LPDIRECT3DRMOBJECT)ik) ==
          D3DRMERR_BADOBJECT);
    IDirect3DRMInterpolator_Release(outer);
  }

  /* A light interpolator. */
  lik = make_ik(rm, &CLSID_CDirect3DRMLightInterpolator);
  if (lik && light) {
    CHECK(IDirect3DRMInterpolator_QueryInterface(lik, &IID_IDirect3DRMLight, (void **)&kl) ==
          D3DRM_OK);
    if (kl) {
      CHECK(IDirect3DRMInterpolator_SetIndex(lik, 0.0f) == D3DRM_OK);
      CHECK(IDirect3DRMLight_SetRange(kl, 1.0f) == D3DRM_OK);
      CHECK(IDirect3DRMLight_SetColorRGB(kl, 0.0f, 0.0f, 0.0f) == D3DRM_OK);
      CHECK(IDirect3DRMInterpolator_SetIndex(lik, 1.0f) == D3DRM_OK);
      CHECK(IDirect3DRMLight_SetRange(kl, 3.0f) == D3DRM_OK);
      CHECK(IDirect3DRMLight_SetColorRGB(kl, 1.0f, 0.0f, 0.0f) == D3DRM_OK);
      CHECK(IDirect3DRMInterpolator_AttachObject(lik, (LPDIRECT3DRMOBJECT)light) == D3DRM_OK);
      CHECK(IDirect3DRMInterpolator_Interpolate(lik, 0.5f, NULL, 0) == D3DRM_OK);
      CHECK(near(IDirect3DRMLight_GetRange(light), 2.0f));
      CHECK(fabs(D3DRMColorGetRed(IDirect3DRMLight_GetColor(light)) - 0.5f) < 0.01f);
      IDirect3DRMLight_Release(kl);
    }
  }
  if (lik)
    IDirect3DRMInterpolator_Release(lik);

  /* A material interpolator. */
  mik = make_ik(rm, &CLSID_CDirect3DRMMaterialInterpolator);
  CHECK(IDirect3DRM_CreateMaterial(rm, 1.0f, &mat) == D3DRM_OK);
  if (mik && mat) {
    CHECK(IDirect3DRMInterpolator_QueryInterface(mik, &IID_IDirect3DRMMaterial, (void **)&km) ==
          D3DRM_OK);
    if (km) {
      CHECK(IDirect3DRMInterpolator_SetIndex(mik, 0.0f) == D3DRM_OK);
      CHECK(IDirect3DRMMaterial_SetPower(km, 10.0f) == D3DRM_OK);
      CHECK(IDirect3DRMInterpolator_SetIndex(mik, 2.0f) == D3DRM_OK);
      CHECK(IDirect3DRMMaterial_SetPower(km, 20.0f) == D3DRM_OK);
      CHECK(IDirect3DRMInterpolator_Interpolate(mik, 1.0f, (LPDIRECT3DRMOBJECT)mat, 0) ==
            D3DRM_OK);
      CHECK(near(IDirect3DRMMaterial_GetPower(mat), 15.0f));
      IDirect3DRMMaterial_Release(km);
    }
  }
  if (mik)
    IDirect3DRMInterpolator_Release(mik);
  if (mat)
    IDirect3DRMMaterial_Release(mat);
  if (light)
    IDirect3DRMLight_Release(light);
  IDirect3DRMFrame_Release(kf);
  CHECK(IDirect3DRMInterpolator_Release(ik) == 0);
  IDirect3DRMFrame_Release(frame);
  IDirect3DRMFrame_Release(frame2);
}

int main(void) {
  HWND hwnd = SgfxCreateWindow("d3drm test", 320, 200);
  LPDIRECTDRAW dd = NULL;
  LPDIRECT3DRM rm = NULL;
  test_math();
  CHECK(Direct3DRMCreate(&rm) == D3DRM_OK);
  CHECK(hwnd != NULL);
  if (rm && hwnd) {
    test_objects(rm);
    test_frames(rm);
    test_meshes(rm);
    test_xfile(rm);
    test_anim(rm);
    test_pick(rm);
    test_pick2(rm);
    test_clone(rm);
    test_pmesh(rm);
    test_interp(rm);
    CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
    CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
    CHECK(dd->lpVtbl->SetDisplayMode(dd, 320, 200, 16) == DD_OK);
    test_render(rm, dd);
    CHECK(IDirect3DRM_Release(rm) == 0);
    CHECK(dd->lpVtbl->Release(dd) == 0);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("d3drm");
}
