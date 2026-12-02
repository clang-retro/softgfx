#!/usr/bin/env python3
"""gen-d3drm.py - writes include/d3drmobj.h, include/d3drm.h and
include/d3drmwin.h from the interface lists in this file.

Direct3D retained mode has many interfaces, and C programs call each
method through a macro (IDirect3DRMFrame3_AddChild). This script writes
the interface declarations and the macros, so that they agree.

Run it from the root of softgfx:  python3 tools/gen-d3drm.py

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import re
import sys

# The methods of IUnknown and of IDirect3DRMObject.
UNKNOWN = [
    "HRESULT QueryInterface(REFIID riid, LPVOID FAR *ppvObj)",
    "ULONG AddRef()",
    "ULONG Release()",
]
OBJECT = [
    "HRESULT Clone(LPUNKNOWN pUnkOuter, REFIID riid, LPVOID FAR *ppvObj)",
    "HRESULT AddDestroyCallback(D3DRMOBJECTCALLBACK cb, LPVOID arg)",
    "HRESULT DeleteDestroyCallback(D3DRMOBJECTCALLBACK cb, LPVOID arg)",
    "HRESULT SetAppData(DWORD data)",
    "DWORD GetAppData()",
    "HRESULT SetName(LPCSTR name)",
    "HRESULT GetName(LPDWORD size, LPSTR name)",
    "HRESULT GetClassName(LPDWORD size, LPSTR name)",
]

# The methods of each version of the device, with the types of the
# version.
def device(v):
    """Gives the methods of IDirect3DRMDevice version v (1 to 3)."""
    dev = {1: "LPDIRECT3DRMDEVICE", 2: "LPDIRECT3DRMDEVICE2", 3: "LPDIRECT3DRMDEVICE3"}[v]
    cb = {1: "D3DRMUPDATECALLBACK", 2: "D3DRMUPDATECALLBACK", 3: "D3DRMDEVICE3UPDATECALLBACK"}[v]
    m = [
        "HRESULT Init(ULONG width, ULONG height)",
        "HRESULT InitFromD3D(LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev)",
        "HRESULT InitFromClipper(LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, int height)",
        "HRESULT Update()",
        "HRESULT AddUpdateCallback(%s cb, LPVOID arg)" % cb,
        "HRESULT DeleteUpdateCallback(%s cb, LPVOID arg)" % cb,
        "HRESULT SetBufferCount(DWORD count)",
        "DWORD GetBufferCount()",
        "HRESULT SetDither(BOOL dither)",
        "HRESULT SetShades(DWORD shades)",
        "HRESULT SetQuality(D3DRMRENDERQUALITY quality)",
        "HRESULT SetTextureQuality(D3DRMTEXTUREQUALITY quality)",
        "HRESULT GetViewports(LPDIRECT3DRMVIEWPORTARRAY FAR *array)",
        "BOOL GetDither()",
        "DWORD GetShades()",
        "DWORD GetHeight()",
        "DWORD GetWidth()",
        "DWORD GetTrianglesDrawn()",
        "DWORD GetWireframeOptions()",
        "D3DRMRENDERQUALITY GetQuality()",
        "D3DCOLORMODEL GetColorModel()",
        "D3DRMTEXTUREQUALITY GetTextureQuality()",
        "HRESULT GetDirect3DDevice(LPDIRECT3DDEVICE FAR *dev)",
    ]
    if v >= 2:
        m += [
            "HRESULT InitFromD3D2(LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev)",
            "HRESULT InitFromSurface(LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE back)",
            "HRESULT SetRenderMode(DWORD flags)",
            "DWORD GetRenderMode()",
            "HRESULT GetDirect3DDevice2(LPDIRECT3DDEVICE2 FAR *dev)",
        ]
    if v >= 3:
        m += [
            "HRESULT FindPreferredTextureFormat(DWORD bitdepths, DWORD flags, LPDDPIXELFORMAT pf)",
            "HRESULT RenderStateChange(D3DRENDERSTATETYPE type, DWORD val, DWORD flags)",
            "HRESULT LightStateChange(D3DLIGHTSTATETYPE type, DWORD val, DWORD flags)",
            "HRESULT GetStateChangeOptions(DWORD state_class, DWORD state, LPDWORD flags)",
            "HRESULT SetStateChangeOptions(DWORD state_class, DWORD state, DWORD flags)",
        ]
    del dev
    return m


def viewport(v):
    """Gives the methods of IDirect3DRMViewport version v (1 or 2)."""
    dev = "LPDIRECT3DRMDEVICE" if v == 1 else "LPDIRECT3DRMDEVICE3"
    fr = "LPDIRECT3DRMFRAME" if v == 1 else "LPDIRECT3DRMFRAME3"
    return [
        "HRESULT Init(%s dev, %s camera, DWORD x, DWORD y, DWORD width, DWORD height)" % (dev, fr),
        "HRESULT Clear()" if v == 1 else "HRESULT Clear(DWORD flags)",
        "HRESULT Render(%s frame)" % fr,
        "HRESULT SetFront(D3DVALUE front)",
        "HRESULT SetBack(D3DVALUE back)",
        "HRESULT SetField(D3DVALUE field)",
        "HRESULT SetUniformScaling(BOOL scale)",
        "HRESULT SetCamera(%s camera)" % fr,
        "HRESULT SetProjection(D3DRMPROJECTIONTYPE type)",
        "HRESULT Transform(D3DRMVECTOR4D FAR *d, D3DVECTOR FAR *s)",
        "HRESULT InverseTransform(D3DVECTOR FAR *d, D3DRMVECTOR4D FAR *s)",
        "HRESULT Configure(LONG x, LONG y, DWORD width, DWORD height)",
        "HRESULT ForceUpdate(DWORD x1, DWORD y1, DWORD x2, DWORD y2)",
        "HRESULT SetPlane(D3DVALUE left, D3DVALUE right, D3DVALUE bottom, D3DVALUE top)",
        "HRESULT GetCamera(%s FAR *camera)" % fr,
        "HRESULT GetDevice(%s FAR *dev)" % dev,
        "HRESULT GetPlane(D3DVALUE FAR *left, D3DVALUE FAR *right, D3DVALUE FAR *bottom, "
        "D3DVALUE FAR *top)",
        "HRESULT Pick(LONG x, LONG y, LPDIRECT3DRMPICKEDARRAY FAR *visuals)",
        "BOOL GetUniformScaling()",
        "LONG GetX()",
        "LONG GetY()",
        "DWORD GetWidth()",
        "DWORD GetHeight()",
        "D3DVALUE GetField()",
        "D3DVALUE GetBack()",
        "D3DVALUE GetFront()",
        "D3DRMPROJECTIONTYPE GetProjection()",
        "HRESULT GetDirect3DViewport(LPDIRECT3DVIEWPORT FAR *viewport)",
    ]


def frame(v):
    """Gives the methods of IDirect3DRMFrame version v (1 to 3)."""
    fr = {1: "LPDIRECT3DRMFRAME", 2: "LPDIRECT3DRMFRAME", 3: "LPDIRECT3DRMFRAME3"}[v]
    me = {1: "LPDIRECT3DRMFRAME", 2: "LPDIRECT3DRMFRAME", 3: "LPDIRECT3DRMFRAME3"}[v]
    tex = "LPDIRECT3DRMTEXTURE" if v < 3 else "LPDIRECT3DRMTEXTURE3"
    vis = "LPDIRECT3DRMVISUAL" if v < 3 else "LPUNKNOWN"
    mcb = "D3DRMFRAMEMOVECALLBACK" if v < 3 else "D3DRMFRAME3MOVECALLBACK"
    m = [
        "HRESULT AddChild(%s child)" % me,
        "HRESULT AddLight(LPDIRECT3DRMLIGHT light)",
        ("HRESULT AddMoveCallback(%s cb, LPVOID arg)" % mcb)
        if v < 3 else "HRESULT AddMoveCallback(%s cb, LPVOID arg, DWORD flags)" % mcb,
        "HRESULT AddTransform(D3DRMCOMBINETYPE type, D3DRMMATRIX4D matrix)",
        "HRESULT AddTranslation(D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT AddScale(D3DRMCOMBINETYPE type, D3DVALUE sx, D3DVALUE sy, D3DVALUE sz)",
        "HRESULT AddRotation(D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y, D3DVALUE z, "
        "D3DVALUE theta)",
        "HRESULT AddVisual(%s visual)" % vis,
        "HRESULT GetChildren(LPDIRECT3DRMFRAMEARRAY FAR *children)",
        "D3DCOLOR GetColor()",
        "HRESULT GetLights(LPDIRECT3DRMLIGHTARRAY FAR *lights)",
        "D3DRMMATERIALMODE GetMaterialMode()",
        "HRESULT GetParent(%s FAR *parent)" % me,
        "HRESULT GetPosition(%s reference, LPD3DVECTOR return_position)" % fr,
        "HRESULT GetRotation(%s reference, LPD3DVECTOR axis, LPD3DVALUE return_theta)" % fr,
        "HRESULT GetScene(%s FAR *scene)" % me,
        "D3DRMSORTMODE GetSortMode()",
        "HRESULT GetTexture(%s FAR *tex)" % tex,
        ("HRESULT GetTransform(D3DRMMATRIX4D return_matrix)" if v < 3 else
         "HRESULT GetTransform(%s reference, D3DRMMATRIX4D return_matrix)" % fr),
        "HRESULT GetVelocity(%s reference, LPD3DVECTOR return_velocity, BOOL with_rotation)" % fr,
        "HRESULT GetOrientation(%s reference, LPD3DVECTOR dir, LPD3DVECTOR up)" % fr,
        ("HRESULT GetVisuals(LPDIRECT3DRMVISUALARRAY FAR *visuals)" if v < 3 else
         "HRESULT GetVisuals(LPDWORD count, LPUNKNOWN FAR *visuals)"),
    ]
    if v < 3:
        m.append("HRESULT GetTextureTopology(BOOL FAR *wrap_u, BOOL FAR *wrap_v)")
    m += [
        "HRESULT InverseTransform(D3DVECTOR FAR *d, D3DVECTOR FAR *s)",
        "HRESULT Load(LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, "
        "D3DRMLOADTEXTURE%sCALLBACK cb, LPVOID arg)" % ("" if v < 3 else "3"),
        "HRESULT LookAt(%s target, %s reference, D3DRMFRAMECONSTRAINT constraint)" % (fr, fr),
        "HRESULT Move(D3DVALUE delta)",
        "HRESULT DeleteChild(%s child)" % me,
        "HRESULT DeleteLight(LPDIRECT3DRMLIGHT light)",
        "HRESULT DeleteMoveCallback(%s cb, LPVOID arg)" % mcb,
        "HRESULT DeleteVisual(%s visual)" % vis,
        "D3DCOLOR GetSceneBackground()",
        "HRESULT GetSceneBackgroundDepth(LPDIRECTDRAWSURFACE FAR *surface)",
        "D3DCOLOR GetSceneFogColor()",
        "BOOL GetSceneFogEnable()",
        "D3DRMFOGMODE GetSceneFogMode()",
        "HRESULT GetSceneFogParams(D3DVALUE FAR *return_start, D3DVALUE FAR *return_end, "
        "D3DVALUE FAR *return_density)",
        "HRESULT SetSceneBackground(D3DCOLOR color)",
        "HRESULT SetSceneBackgroundRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
        "HRESULT SetSceneBackgroundDepth(LPDIRECTDRAWSURFACE surface)",
        "HRESULT SetSceneBackgroundImage(%s texture)" % tex,
        "HRESULT SetSceneFogEnable(BOOL enable)",
        "HRESULT SetSceneFogColor(D3DCOLOR color)",
        "HRESULT SetSceneFogMode(D3DRMFOGMODE mode)",
        "HRESULT SetSceneFogParams(D3DVALUE start, D3DVALUE end, D3DVALUE density)",
        "HRESULT SetColor(D3DCOLOR color)",
        "HRESULT SetColorRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
        "D3DRMZBUFFERMODE GetZbufferMode()",
        "HRESULT SetMaterialMode(D3DRMMATERIALMODE mode)",
        "HRESULT SetOrientation(%s reference, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, "
        "D3DVALUE ux, D3DVALUE uy, D3DVALUE uz)" % fr,
        "HRESULT SetPosition(%s reference, D3DVALUE x, D3DVALUE y, D3DVALUE z)" % fr,
        "HRESULT SetRotation(%s reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, "
        "D3DVALUE theta)" % fr,
        "HRESULT SetSortMode(D3DRMSORTMODE mode)",
        "HRESULT SetTexture(%s texture)" % tex,
    ]
    if v < 3:
        m.append("HRESULT SetTextureTopology(BOOL wrap_u, BOOL wrap_v)")
    m += [
        "HRESULT SetVelocity(%s reference, D3DVALUE x, D3DVALUE y, D3DVALUE z, "
        "BOOL with_rotation)" % fr,
        "HRESULT SetZbufferMode(D3DRMZBUFFERMODE mode)",
        "HRESULT Transform(D3DVECTOR FAR *d, D3DVECTOR FAR *s)",
    ]
    if v >= 2:
        mat = "LPDIRECT3DRMMATERIAL" if v == 2 else "LPDIRECT3DRMMATERIAL2"
        if v == 2:
            m.append("HRESULT AddMoveCallback2(D3DRMFRAMEMOVECALLBACK cb, LPVOID arg, DWORD flags)")
        m += [
            "HRESULT GetBox(LPD3DRMBOX box)",
            "BOOL GetBoxEnable()",
            "HRESULT GetAxes(LPD3DVECTOR dir, LPD3DVECTOR up)",
            "HRESULT GetMaterial(%s FAR *material)" % mat,
            "BOOL GetInheritAxes()",
            "HRESULT GetHierarchyBox(LPD3DRMBOX box)",
            "HRESULT SetBox(LPD3DRMBOX box)",
            "HRESULT SetBoxEnable(BOOL enable)",
            "HRESULT SetAxes(D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, "
            "D3DVALUE uz)",
            "HRESULT SetInheritAxes(BOOL inherit_from_parent)",
            "HRESULT SetMaterial(%s material)" % mat,
            "HRESULT SetQuaternion(%s reference, D3DRMQUATERNION FAR *q)" % fr,
            "HRESULT RayPick(%s reference, LPD3DRMRAY ray, DWORD flags, "
            "LPDIRECT3DRMPICKED2ARRAY FAR *return_visuals)" % fr,
            "HRESULT Save(LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags)",
        ]
    if v >= 3:
        m += [
            "HRESULT TransformVectors(%s reference, DWORD num, LPD3DVECTOR dst, LPD3DVECTOR src)"
            % fr,
            "HRESULT InverseTransformVectors(%s reference, DWORD num, LPD3DVECTOR dst, "
            "LPD3DVECTOR src)" % fr,
            "HRESULT SetTraversalOptions(DWORD flags)",
            "HRESULT GetTraversalOptions(LPDWORD flags)",
            "HRESULT SetSceneFogMethod(DWORD flags)",
            "HRESULT GetSceneFogMethod(LPDWORD flags)",
            "HRESULT SetMaterialOverride(LPD3DRMMATERIALOVERRIDE override)",
            "HRESULT GetMaterialOverride(LPD3DRMMATERIALOVERRIDE override)",
        ]
    return m


MESH = [
    "HRESULT Scale(D3DVALUE sx, D3DVALUE sy, D3DVALUE sz)",
    "HRESULT Translate(D3DVALUE tx, D3DVALUE ty, D3DVALUE tz)",
    "HRESULT GetBox(LPD3DRMBOX box)",
    "HRESULT AddGroup(unsigned vertex_count, unsigned face_count, unsigned vertex_per_face, "
    "unsigned FAR *face_data, D3DRMGROUPINDEX FAR *return_id)",
    "HRESULT SetVertices(D3DRMGROUPINDEX id, unsigned index, unsigned count, "
    "D3DRMVERTEX FAR *values)",
    "HRESULT SetGroupColor(D3DRMGROUPINDEX id, D3DCOLOR value)",
    "HRESULT SetGroupColorRGB(D3DRMGROUPINDEX id, D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
    "HRESULT SetGroupMapping(D3DRMGROUPINDEX id, D3DRMMAPPING value)",
    "HRESULT SetGroupQuality(D3DRMGROUPINDEX id, D3DRMRENDERQUALITY value)",
    "HRESULT SetGroupMaterial(D3DRMGROUPINDEX id, LPDIRECT3DRMMATERIAL value)",
    "HRESULT SetGroupTexture(D3DRMGROUPINDEX id, LPDIRECT3DRMTEXTURE value)",
    "unsigned GetGroupCount()",
    "HRESULT GetGroup(D3DRMGROUPINDEX id, unsigned FAR *vertex_count, unsigned FAR *face_count, "
    "unsigned FAR *vertex_per_face, DWORD FAR *face_data_size, unsigned FAR *face_data)",
    "HRESULT GetVertices(D3DRMGROUPINDEX id, DWORD index, DWORD count, D3DRMVERTEX FAR *returnPtr)",
    "D3DCOLOR GetGroupColor(D3DRMGROUPINDEX id)",
    "D3DRMMAPPING GetGroupMapping(D3DRMGROUPINDEX id)",
    "D3DRMRENDERQUALITY GetGroupQuality(D3DRMGROUPINDEX id)",
    "HRESULT GetGroupMaterial(D3DRMGROUPINDEX id, LPDIRECT3DRMMATERIAL FAR *returnPtr)",
    "HRESULT GetGroupTexture(D3DRMGROUPINDEX id, LPDIRECT3DRMTEXTURE FAR *returnPtr)",
]


def meshbuilder(v):
    """Gives the methods of IDirect3DRMMeshBuilder version v (1 to 3)."""
    mb = {1: "LPDIRECT3DRMMESHBUILDER", 2: "LPDIRECT3DRMMESHBUILDER", 3: "LPDIRECT3DRMMESHBUILDER3"}[v]
    fr = "LPDIRECT3DRMFRAME" if v < 3 else "LPDIRECT3DRMFRAME3"
    face = "LPDIRECT3DRMFACE" if v < 3 else "LPDIRECT3DRMFACE2"
    tex = "LPDIRECT3DRMTEXTURE" if v < 3 else "LPDIRECT3DRMTEXTURE3"
    mat = "LPDIRECT3DRMMATERIAL" if v < 3 else "LPDIRECT3DRMMATERIAL2"
    m = [
        "HRESULT Load(LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, "
        "D3DRMLOADTEXTURE%sCALLBACK cb, LPVOID arg)" % ("" if v < 3 else "3"),
        "HRESULT Save(LPCSTR filename, D3DRMXOFFORMAT format, D3DRMSAVEOPTIONS flags)",
        "HRESULT Scale(D3DVALUE sx, D3DVALUE sy, D3DVALUE sz)",
        "HRESULT Translate(D3DVALUE tx, D3DVALUE ty, D3DVALUE tz)",
        "HRESULT SetColorSource(D3DRMCOLORSOURCE source)",
        "HRESULT GetBox(LPD3DRMBOX box)",
        ("HRESULT GenerateNormals()" if v < 3 else
         "HRESULT GenerateNormals(D3DVALUE crease, DWORD flags)"),
        "D3DRMCOLORSOURCE GetColorSource()",
        "HRESULT AddMesh(LPDIRECT3DRMMESH mesh)",
        ("HRESULT AddMeshBuilder(%s mesh_builder)" % mb if v < 3 else
         "HRESULT AddMeshBuilder(%s mesh_builder, DWORD flags)" % mb),
        "HRESULT AddFrame(%s frame)" % fr,
        "HRESULT AddFace(%s face)" % face,
        "HRESULT AddFaces(DWORD vertex_count, D3DVECTOR FAR *vertices, DWORD normal_count, "
        "D3DVECTOR FAR *normals, DWORD FAR *face_data, LPDIRECT3DRMFACEARRAY FAR *array)",
        "HRESULT ReserveSpace(DWORD vertex_count, DWORD normal_count, DWORD face_count)",
        "HRESULT SetColorRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
        "HRESULT SetColor(D3DCOLOR color)",
        "HRESULT SetTexture(%s texture)" % tex,
        "HRESULT SetMaterial(%s material)" % mat,
        "HRESULT SetTextureTopology(BOOL wrap_u, BOOL wrap_v)",
        "HRESULT SetQuality(D3DRMRENDERQUALITY quality)",
        "HRESULT SetPerspective(BOOL enable)",
        "HRESULT SetVertex(DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT SetNormal(DWORD index, D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT SetTextureCoordinates(DWORD index, D3DVALUE u, D3DVALUE v)",
        "HRESULT SetVertexColor(DWORD index, D3DCOLOR color)",
        "HRESULT SetVertexColorRGB(DWORD index, D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
        "HRESULT GetFaces(LPDIRECT3DRMFACEARRAY FAR *array)",
        ("HRESULT GetVertices" if v < 3 else "HRESULT GetGeometry") +
        "(DWORD FAR *vertex_count, D3DVECTOR FAR *vertices, DWORD FAR *normal_count, "
        "D3DVECTOR FAR *normals, DWORD FAR *face_data_size, DWORD FAR *face_data)",
        "HRESULT GetTextureCoordinates(DWORD index, D3DVALUE FAR *u, D3DVALUE FAR *v)",
        "int AddVertex(D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "int AddNormal(D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT CreateFace(%s FAR *face)" % face,
        "D3DRMRENDERQUALITY GetQuality()",
        "BOOL GetPerspective()",
        "int GetFaceCount()",
        "int GetVertexCount()",
        "D3DCOLOR GetVertexColor(DWORD index)",
        "HRESULT CreateMesh(LPDIRECT3DRMMESH FAR *mesh)",
    ]
    if v == 2:
        m += [
            "HRESULT GenerateNormals2(D3DVALUE crease, DWORD flags)",
            "HRESULT GetFace(DWORD index, LPDIRECT3DRMFACE FAR *face)",
        ]
    if v == 3:
        m += [
            "HRESULT GetFace(DWORD index, LPDIRECT3DRMFACE2 FAR *face)",
            "HRESULT GetVertex(DWORD index, LPD3DVECTOR vector)",
            "HRESULT GetNormal(DWORD index, LPD3DVECTOR vector)",
            "HRESULT DeleteVertices(DWORD first, DWORD count)",
            "HRESULT DeleteNormals(DWORD first, DWORD count)",
            "HRESULT DeleteFace(LPDIRECT3DRMFACE2 face)",
            "HRESULT Empty(DWORD flags)",
            "HRESULT Optimize(DWORD flags)",
            "HRESULT AddFacesIndexed(DWORD flags, DWORD FAR *data, DWORD FAR *start, "
            "DWORD FAR *count)",
            "HRESULT CreateSubMesh(LPUNKNOWN FAR *mesh)",
            "HRESULT GetParentMesh(DWORD flags, LPUNKNOWN FAR *parent)",
            "HRESULT GetSubMeshes(LPDWORD count, LPUNKNOWN FAR *meshes)",
            "HRESULT DeleteSubMesh(LPUNKNOWN mesh)",
            "HRESULT Enable(DWORD flags)",
            "HRESULT GetEnable(DWORD FAR *flags)",
            "HRESULT AddTriangles(DWORD flags, DWORD format, DWORD vertex_count, LPVOID data)",
            "HRESULT SetVertices(DWORD start, DWORD count, LPD3DVECTOR vector)",
            "HRESULT GetVertices(DWORD start, DWORD FAR *count, LPD3DVECTOR vector)",
            "HRESULT SetNormals(DWORD start, DWORD count, LPD3DVECTOR vector)",
            "HRESULT GetNormals(DWORD start, DWORD FAR *count, LPD3DVECTOR vector)",
            "int GetNormalCount()",
        ]
    return m


def face(v):
    """Gives the methods of IDirect3DRMFace version v (1 or 2)."""
    tex = "LPDIRECT3DRMTEXTURE" if v == 1 else "LPDIRECT3DRMTEXTURE3"
    mat = "LPDIRECT3DRMMATERIAL" if v == 1 else "LPDIRECT3DRMMATERIAL2"
    return [
        "HRESULT AddVertex(D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT AddVertexAndNormalIndexed(DWORD vertex, DWORD normal)",
        "HRESULT SetColorRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
        "HRESULT SetColor(D3DCOLOR color)",
        "HRESULT SetTexture(%s texture)" % tex,
        "HRESULT SetTextureCoordinates(DWORD vertex, D3DVALUE u, D3DVALUE v)",
        "HRESULT SetMaterial(%s material)" % mat,
        "HRESULT SetTextureTopology(BOOL wrap_u, BOOL wrap_v)",
        "HRESULT GetVertex(DWORD index, LPD3DVECTOR vertex, LPD3DVECTOR normal)",
        "HRESULT GetVertices(DWORD FAR *vertex_count, LPD3DVECTOR coords, LPD3DVECTOR normals)",
        "HRESULT GetTextureCoordinates(DWORD vertex, D3DVALUE FAR *u, D3DVALUE FAR *v)",
        "HRESULT GetTextureTopology(BOOL FAR *wrap_u, BOOL FAR *wrap_v)",
        "HRESULT GetNormal(LPD3DVECTOR normal)",
        "HRESULT GetTexture(%s FAR *texture)" % tex,
        "HRESULT GetMaterial(%s FAR *material)" % mat,
        "int GetVertexCount()",
        "int GetVertexIndex(DWORD which)",
        "int GetTextureCoordinateIndex(DWORD which)",
        "D3DCOLOR GetColor()",
    ]


LIGHT = [
    "HRESULT SetType(D3DRMLIGHTTYPE type)",
    "HRESULT SetColor(D3DCOLOR color)",
    "HRESULT SetColorRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue)",
    "HRESULT SetRange(D3DVALUE range)",
    "HRESULT SetUmbra(D3DVALUE umbra)",
    "HRESULT SetPenumbra(D3DVALUE penumbra)",
    "HRESULT SetConstantAttenuation(D3DVALUE value)",
    "HRESULT SetLinearAttenuation(D3DVALUE value)",
    "HRESULT SetQuadraticAttenuation(D3DVALUE value)",
    "D3DVALUE GetRange()",
    "D3DVALUE GetUmbra()",
    "D3DVALUE GetPenumbra()",
    "D3DVALUE GetConstantAttenuation()",
    "D3DVALUE GetLinearAttenuation()",
    "D3DVALUE GetQuadraticAttenuation()",
    "D3DCOLOR GetColor()",
    "D3DRMLIGHTTYPE GetType()",
    "HRESULT SetEnableFrame(LPDIRECT3DRMFRAME frame)",
    "HRESULT GetEnableFrame(LPDIRECT3DRMFRAME FAR *frame)",
]


def texture(v):
    """Gives the methods of IDirect3DRMTexture version v (1 to 3)."""
    m = [
        "HRESULT InitFromFile(const char FAR *filename)",
        "HRESULT InitFromSurface(LPDIRECTDRAWSURFACE surface)",
        "HRESULT InitFromResource(HRSRC resource)",
        ("HRESULT Changed(BOOL pixels, BOOL palette)" if v < 3 else
         "HRESULT Changed(DWORD flags, DWORD count, LPRECT rects)"),
        "HRESULT SetColors(DWORD colors)",
        "HRESULT SetShades(DWORD shades)",
        "HRESULT SetDecalSize(D3DVALUE width, D3DVALUE height)",
        "HRESULT SetDecalOrigin(LONG x, LONG y)",
        "HRESULT SetDecalScale(DWORD scale)",
        "HRESULT SetDecalTransparency(BOOL transparency)",
        "HRESULT SetDecalTransparentColor(D3DCOLOR color)",
        "HRESULT GetDecalSize(D3DVALUE FAR *width, D3DVALUE FAR *height)",
        "HRESULT GetDecalOrigin(LONG FAR *x, LONG FAR *y)",
        "D3DRMIMAGE FAR *GetImage()",
        "DWORD GetShades()",
        "DWORD GetColors()",
        "DWORD GetDecalScale()",
        "BOOL GetDecalTransparency()",
        "D3DCOLOR GetDecalTransparentColor()",
    ]
    if v >= 2:
        m += [
            "HRESULT InitFromImage(LPD3DRMIMAGE image)",
            "HRESULT InitFromResource2(HMODULE module, LPCSTR name, LPCSTR type)",
            "HRESULT GenerateMIPMap(DWORD flags)",
        ]
    if v >= 3:
        m += [
            "HRESULT GetSurface(DWORD flags, LPDIRECTDRAWSURFACE FAR *surface)",
            "HRESULT SetCacheOptions(LONG importance, DWORD flags)",
            "HRESULT GetCacheOptions(LPLONG importance, LPDWORD flags)",
            "HRESULT SetDownsampleCallback(D3DRMDOWNSAMPLECALLBACK cb, LPVOID arg)",
            "HRESULT SetValidationCallback(D3DRMVALIDATIONCALLBACK cb, LPVOID arg)",
        ]
    return m


WRAP = [
    "HRESULT Init(D3DRMWRAPTYPE type, LPDIRECT3DRMFRAME reference, D3DVALUE ox, D3DVALUE oy, "
    "D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz, "
    "D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv)",
    "HRESULT Apply(LPDIRECT3DRMOBJECT object)",
    "HRESULT ApplyRelative(LPDIRECT3DRMFRAME frame, LPDIRECT3DRMOBJECT object)",
]


def material(v):
    """Gives the methods of IDirect3DRMMaterial version v (1 or 2)."""
    m = [
        "HRESULT SetPower(D3DVALUE power)",
        "HRESULT SetSpecular(D3DVALUE r, D3DVALUE g, D3DVALUE b)",
        "HRESULT SetEmissive(D3DVALUE r, D3DVALUE g, D3DVALUE b)",
        "D3DVALUE GetPower()",
        "HRESULT GetSpecular(D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b)",
        "HRESULT GetEmissive(D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b)",
    ]
    if v == 2:
        m += [
            "HRESULT GetAmbient(D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b)",
            "HRESULT SetAmbient(D3DVALUE r, D3DVALUE g, D3DVALUE b)",
        ]
    return m


def animation(v):
    """Gives the methods of IDirect3DRMAnimation version v (1 or 2)."""
    m = [
        "HRESULT SetOptions(D3DRMANIMATIONOPTIONS flags)",
        "HRESULT AddRotateKey(D3DVALUE time, D3DRMQUATERNION FAR *q)",
        "HRESULT AddPositionKey(D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT AddScaleKey(D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z)",
        "HRESULT DeleteKey(D3DVALUE time)",
        "HRESULT SetFrame(%s frame)" % ("LPDIRECT3DRMFRAME" if v == 1 else "LPDIRECT3DRMFRAME3"),
        "HRESULT SetTime(D3DVALUE time)",
        "D3DRMANIMATIONOPTIONS GetOptions()",
    ]
    if v == 2:
        m += [
            "HRESULT GetFrame(LPDIRECT3DRMFRAME3 FAR *frame)",
            "HRESULT DeleteKeyByID(DWORD id)",
            "HRESULT AddKey(LPD3DRMANIMATIONKEY key)",
            "HRESULT ModifyKey(LPD3DRMANIMATIONKEY key)",
            "HRESULT GetKeys(D3DVALUE time1, D3DVALUE time2, DWORD FAR *count, "
            "LPD3DRMANIMATIONKEY keys)",
        ]
    return m


def animationset(v):
    """Gives the methods of IDirect3DRMAnimationSet version v (1 or 2)."""
    an = "LPDIRECT3DRMANIMATION" if v == 1 else "LPDIRECT3DRMANIMATION2"
    fr = "LPDIRECT3DRMFRAME" if v == 1 else "LPDIRECT3DRMFRAME3"
    m = [
        "HRESULT AddAnimation(%s animation)" % an,
        "HRESULT Load(LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, "
        "D3DRMLOADTEXTURE%sCALLBACK cb, LPVOID arg, %s parent)" % ("" if v == 1 else "3", fr),
        "HRESULT DeleteAnimation(%s animation)" % an,
        "HRESULT SetTime(D3DVALUE time)",
    ]
    if v == 2:
        m.append("HRESULT GetAnimations(LPDIRECT3DRMANIMATIONARRAY FAR *array)")
    return m


def array(elem_method):
    """Gives the methods of an array interface."""
    return ["DWORD GetSize()", elem_method]


def shadow(v):
    """Gives the methods of IDirect3DRMShadow version v (1 or 2)."""
    if v == 1:
        return [
            "HRESULT Init(LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMLIGHT light, D3DVALUE px, "
            "D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz)",
        ]
    return [
        "HRESULT Init(LPUNKNOWN object, LPDIRECT3DRMLIGHT light, D3DVALUE px, D3DVALUE py, "
        "D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz)",
        "HRESULT GetVisual(LPDIRECT3DRMVISUAL FAR *visual)",
        "HRESULT SetVisual(LPUNKNOWN visual, DWORD flags)",
        "HRESULT GetLight(LPDIRECT3DRMLIGHT FAR *light)",
        "HRESULT SetLight(LPDIRECT3DRMLIGHT light, DWORD flags)",
        "HRESULT GetPlane(LPD3DVALUE px, LPD3DVALUE py, LPD3DVALUE pz, LPD3DVALUE nx, "
        "LPD3DVALUE ny, LPD3DVALUE nz)",
        "HRESULT SetPlane(D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, "
        "D3DVALUE nz, DWORD flags)",
        "HRESULT GetOptions(LPDWORD flags)",
        "HRESULT SetOptions(DWORD flags)",
    ]


def d3drm(v):
    """Gives the methods of IDirect3DRM version v (1 to 3)."""
    s = {1: "", 2: "2", 3: "3"}[v]
    fr = {1: "LPDIRECT3DRMFRAME", 2: "LPDIRECT3DRMFRAME2", 3: "LPDIRECT3DRMFRAME3"}[v]
    frp = "LPDIRECT3DRMFRAME" if v < 3 else "LPDIRECT3DRMFRAME3"
    mb = {1: "LPDIRECT3DRMMESHBUILDER", 2: "LPDIRECT3DRMMESHBUILDER2",
          3: "LPDIRECT3DRMMESHBUILDER3"}[v]
    face_ = "LPDIRECT3DRMFACE" if v < 3 else "LPDIRECT3DRMFACE2"
    anim = "LPDIRECT3DRMANIMATION" if v < 3 else "LPDIRECT3DRMANIMATION2"
    aset = "LPDIRECT3DRMANIMATIONSET" if v < 3 else "LPDIRECT3DRMANIMATIONSET2"
    tex = {1: "LPDIRECT3DRMTEXTURE", 2: "LPDIRECT3DRMTEXTURE2", 3: "LPDIRECT3DRMTEXTURE3"}[v]
    mat = "LPDIRECT3DRMMATERIAL" if v < 3 else "LPDIRECT3DRMMATERIAL2"
    dev = {1: "LPDIRECT3DRMDEVICE", 2: "LPDIRECT3DRMDEVICE2", 3: "LPDIRECT3DRMDEVICE3"}[v]
    vp = "LPDIRECT3DRMVIEWPORT" if v < 3 else "LPDIRECT3DRMVIEWPORT2"
    m = [
        "HRESULT CreateObject(REFCLSID clsid, LPUNKNOWN outer, REFIID iid, LPVOID FAR *out)",
        "HRESULT CreateFrame(%s parent, %s FAR *frame)" % (frp, fr),
        "HRESULT CreateMesh(LPDIRECT3DRMMESH FAR *mesh)",
        "HRESULT CreateMeshBuilder(%s FAR *mesh_builder)" % mb,
        "HRESULT CreateFace(%s FAR *face)" % face_,
        "HRESULT CreateAnimation(%s FAR *animation)" % anim,
        "HRESULT CreateAnimationSet(%s FAR *set)" % aset,
        "HRESULT CreateTexture(LPD3DRMIMAGE image, %s FAR *texture)" % tex,
        "HRESULT CreateLight(D3DRMLIGHTTYPE type, D3DCOLOR color, LPDIRECT3DRMLIGHT FAR *light)",
        "HRESULT CreateLightRGB(D3DRMLIGHTTYPE type, D3DVALUE red, D3DVALUE green, "
        "D3DVALUE blue, LPDIRECT3DRMLIGHT FAR *light)",
        "HRESULT CreateMaterial(D3DVALUE power, %s FAR *material)" % mat,
        "HRESULT CreateDevice(DWORD width, DWORD height, %s FAR *device)" % dev,
        "HRESULT CreateDeviceFromSurface(LPGUID guid, LPDIRECTDRAW dd, "
        "LPDIRECTDRAWSURFACE back, %s FAR *device)" % dev,
        ("HRESULT CreateDeviceFromD3D(LPDIRECT3D d3d, LPDIRECT3DDEVICE d3ddev, %s FAR *device)"
         if v == 1 else
         "HRESULT CreateDeviceFromD3D(LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 d3ddev, %s FAR *device)")
        % dev,
        "HRESULT CreateDeviceFromClipper(LPDIRECTDRAWCLIPPER clipper, LPGUID guid, int width, "
        "int height, %s FAR *device)" % dev,
        "HRESULT CreateTextureFromSurface(LPDIRECTDRAWSURFACE surface, %s FAR *texture)" % tex,
        ("HRESULT CreateShadow(LPDIRECT3DRMVISUAL visual, LPDIRECT3DRMLIGHT light, D3DVALUE px, "
         "D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, "
         "LPDIRECT3DRMVISUAL FAR *shadow)" if v < 3 else
         "HRESULT CreateShadow(LPUNKNOWN object, LPDIRECT3DRMLIGHT light, D3DVALUE px, "
         "D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, "
         "LPDIRECT3DRMSHADOW2 FAR *shadow)"),
        "HRESULT CreateViewport(%s device, %s camera, DWORD x, DWORD y, DWORD width, "
        "DWORD height, %s FAR *viewport)" % (dev if v == 3 else "LPDIRECT3DRMDEVICE", frp, vp),
        "HRESULT CreateWrap(D3DRMWRAPTYPE type, %s reference, D3DVALUE ox, D3DVALUE oy, "
        "D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, "
        "D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su, D3DVALUE sv, "
        "LPDIRECT3DRMWRAP FAR *wrap)" % frp,
        "HRESULT CreateUserVisual(D3DRMUSERVISUALCALLBACK cb, LPVOID arg, "
        "LPDIRECT3DRMUSERVISUAL FAR *visual)",
        "HRESULT LoadTexture(const char FAR *filename, %s FAR *texture)" % tex,
        ("HRESULT LoadTextureFromResource(HRSRC resource, %s FAR *texture)" % tex if v == 1 else
         "HRESULT LoadTextureFromResource(HMODULE module, LPCSTR resource_name, "
         "LPCSTR resource_type, %s FAR *texture)" % tex),
        "HRESULT SetSearchPath(LPCSTR path)",
        "HRESULT AddSearchPath(LPCSTR path)",
        "HRESULT GetSearchPath(DWORD FAR *size, LPSTR path)",
        "HRESULT SetDefaultTextureColors(DWORD colors)",
        "HRESULT SetDefaultTextureShades(DWORD shades)",
        "HRESULT GetDevices(LPDIRECT3DRMDEVICEARRAY FAR *array)",
        "HRESULT GetNamedObject(const char FAR *name, LPDIRECT3DRMOBJECT FAR *object)",
        "HRESULT EnumerateObjects(D3DRMOBJECTCALLBACK cb, LPVOID arg)",
        "HRESULT Load(LPVOID source, LPVOID object_id, LPIID FAR *iids, DWORD iid_count, "
        "D3DRMLOADOPTIONS flags, D3DRMLOADCALLBACK load_cb, LPVOID load_cb_ctx, "
        "D3DRMLOADTEXTURE%sCALLBACK load_tex_cb, LPVOID load_tex_cb_ctx, %s parent_frame)"
        % ("" if v < 3 else "3", frp),
        "HRESULT Tick(D3DVALUE tick)",
    ]
    if v >= 2:
        m.append("HRESULT CreateProgressiveMesh(LPDIRECT3DRMPROGRESSIVEMESH FAR *mesh)")
    if v >= 3:
        m += [
            "HRESULT RegisterClient(REFGUID guid, LPDWORD id)",
            "HRESULT UnregisterClient(REFGUID guid)",
            "HRESULT CreateClippedVisual(LPDIRECT3DRMVISUAL visual, "
            "LPDIRECT3DRMCLIPPEDVISUAL FAR *clipped_visual)",
            "HRESULT SetOptions(DWORD flags)",
            "HRESULT GetOptions(LPDWORD flags)",
        ]
    del s
    return m


PROGRESSIVEMESH = [
    "HRESULT Load(LPVOID filename, LPVOID name, D3DRMLOADOPTIONS options, "
    "D3DRMLOADTEXTURECALLBACK cb, LPVOID arg)",
    "HRESULT GetLoadStatus(LPD3DRMPMESHLOADSTATUS status)",
    "HRESULT SetMinRenderDetail(D3DVALUE value)",
    "HRESULT Abort(DWORD flags)",
    "HRESULT GetFaceDetail(LPDWORD count)",
    "HRESULT GetVertexDetail(LPDWORD count)",
    "HRESULT SetFaceDetail(DWORD count)",
    "HRESULT SetVertexDetail(DWORD count)",
    "HRESULT GetFaceDetailRange(LPDWORD min_count, LPDWORD max_count)",
    "HRESULT GetVertexDetailRange(LPDWORD min_count, LPDWORD max_count)",
    "HRESULT GetDetail(D3DVALUE FAR *detail)",
    "HRESULT SetDetail(D3DVALUE detail)",
    "HRESULT RegisterEvents(HANDLE event, DWORD flags, DWORD reserved)",
    "HRESULT CreateMesh(LPDIRECT3DRMMESH FAR *mesh)",
    "HRESULT Duplicate(LPDIRECT3DRMPROGRESSIVEMESH FAR *mesh)",
    "HRESULT GetBox(LPD3DRMBOX box)",
    "HRESULT SetQuality(D3DRMRENDERQUALITY quality)",
    "HRESULT GetQuality(LPD3DRMRENDERQUALITY quality)",
]

CLIPPEDVISUAL = [
    "HRESULT Init(LPDIRECT3DRMVISUAL visual)",
    "HRESULT AddPlane(LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, LPD3DVECTOR normal, "
    "DWORD flags, LPDWORD id)",
    "HRESULT DeletePlane(DWORD id, DWORD flags)",
    "HRESULT GetPlaneIDs(LPDWORD count, LPDWORD id, DWORD flags)",
    "HRESULT GetPlane(DWORD id, LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, "
    "LPD3DVECTOR normal, DWORD flags)",
    "HRESULT SetPlane(DWORD id, LPDIRECT3DRMFRAME3 reference, LPD3DVECTOR point, "
    "LPD3DVECTOR normal, DWORD flags)",
]

INTERPOLATOR = [
    "HRESULT AttachObject(LPDIRECT3DRMOBJECT object)",
    "HRESULT GetAttachedObjects(LPDIRECT3DRMOBJECTARRAY FAR *array)",
    "HRESULT DetachObject(LPDIRECT3DRMOBJECT object)",
    "HRESULT SetIndex(D3DVALUE index)",
    "D3DVALUE GetIndex()",
    "HRESULT Interpolate(D3DVALUE index, LPDIRECT3DRMOBJECT object, "
    "D3DRMINTERPOLATIONOPTIONS options)",
]

WINDEVICE = [
    "HRESULT HandlePaint(HDC dc)",
    "HRESULT HandleActivate(WORD wparam)",
]

# (interface, base, methods, the pointer type name, GUID) in the order
# of the declarations. Each base adds its methods before the methods of
# the interface.
G = "{0x%08X, 0x%04X, 0x%04X, {%s}}"


def guid(text):
    """Writes the arguments of DEFINE_GUID for a GUID in the registry format."""
    p = text.split("-")
    b = bytes.fromhex(p[3] + p[4])
    return "0x%s, 0x%s, 0x%s, %s" % (p[0].upper(), p[1].upper(), p[2].upper(),
                                     ", ".join("0x%02X" % x for x in b))


OBJ_IFACES = [
    # name, base, extra methods, GUID
    ("IDirect3DRMObject", "IUnknown", OBJECT, "eb16cb00-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMVisual", "IDirect3DRMObject", [], "eb16cb04-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMDevice", "IDirect3DRMObject", device(1), "e9e19280-6e05-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRMDevice2", "IDirect3DRMObject", device(2),
     "4516ec78-8f20-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMDevice3", "IDirect3DRMObject", device(3),
     "549f498b-bfeb-11d1-8ed8-00a0c967a482"),
    ("IDirect3DRMViewport", "IDirect3DRMObject", viewport(1),
     "eb16cb02-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMViewport2", "IDirect3DRMObject", viewport(2),
     "4a1b1be6-bfed-11d1-8ed8-00a0c967a482"),
    ("IDirect3DRMFrame", "IDirect3DRMVisual", frame(1), "eb16cb03-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMFrame2", "IDirect3DRMVisual", frame(2), "c3dfbd60-3988-11d0-9ec2-0000c0291ac3"),
    ("IDirect3DRMFrame3", "IDirect3DRMVisual", frame(3), "ff6b7f70-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMMesh", "IDirect3DRMVisual", MESH, "a3a80d01-6e12-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRMMeshBuilder", "IDirect3DRMVisual", meshbuilder(1),
     "a3a80d02-6e12-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRMMeshBuilder2", "IDirect3DRMVisual", meshbuilder(2),
     "4516ec77-8f20-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMMeshBuilder3", "IDirect3DRMVisual", meshbuilder(3),
     "ff6b7f71-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMFace", "IDirect3DRMObject", face(1), "eb16cb07-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMFace2", "IDirect3DRMObject", face(2), "4516ec81-8f20-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMLight", "IDirect3DRMObject", LIGHT, "eb16cb08-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMTexture", "IDirect3DRMVisual", texture(1),
     "eb16cb09-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMTexture2", "IDirect3DRMVisual", texture(2),
     "120f30c0-1629-11d0-941c-0080c80cfa7b"),
    ("IDirect3DRMTexture3", "IDirect3DRMVisual", texture(3),
     "ff6b7f73-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMWrap", "IDirect3DRMObject", WRAP, "eb16cb0a-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMMaterial", "IDirect3DRMObject", material(1),
     "eb16cb0b-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMMaterial2", "IDirect3DRMObject", material(2),
     "ff6b7f75-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMAnimation", "IDirect3DRMObject", animation(1),
     "eb16cb0d-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMAnimation2", "IDirect3DRMObject", animation(2),
     "ff6b7f77-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMAnimationSet", "IDirect3DRMObject", animationset(1),
     "eb16cb0e-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMAnimationSet2", "IDirect3DRMObject", animationset(2),
     "ff6b7f79-a40e-11d1-91f9-0000f8758e66"),
    ("IDirect3DRMUserVisual", "IDirect3DRMVisual",
     ["HRESULT Init(D3DRMUSERVISUALCALLBACK cb, LPVOID arg)"],
     "59163de0-6d43-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRMShadow", "IDirect3DRMVisual", shadow(1), "af359780-6ba3-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRMShadow2", "IDirect3DRMVisual", shadow(2), "86b44e25-9c82-11d1-bb0b-00a0c981a0a6"),
    ("IDirect3DRMProgressiveMesh", "IDirect3DRMVisual", PROGRESSIVEMESH,
     "4516ec79-8f20-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMClippedVisual", "IDirect3DRMVisual", CLIPPEDVISUAL,
     "5434e733-6d66-11d1-bb0b-0000f875865a"),
    ("IDirect3DRMInterpolator", "IDirect3DRMObject", INTERPOLATOR,
     "242f6bc1-3849-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMArray", "IUnknown", ["DWORD GetSize()"], "242f6bc2-3849-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMObjectArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMOBJECT FAR *element)"),
     "242f6bc3-3849-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRMDeviceArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMDEVICE FAR *element)"),
     "eb16cb0e-d271-11ce-ac48-0000c03825a2"),
    ("IDirect3DRMViewportArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMVIEWPORT FAR *element)"),
     "eb16cb11-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMFrameArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMFRAME FAR *element)"),
     "eb16cb12-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMVisualArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMVISUAL FAR *element)"),
     "eb16cb13-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMLightArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMLIGHT FAR *element)"),
     "eb16cb14-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMPickedArray", "IUnknown",
     array("HRESULT GetPick(DWORD index, LPDIRECT3DRMVISUAL FAR *visual, "
           "LPDIRECT3DRMFRAMEARRAY FAR *frame_array, LPD3DRMPICKDESC pick_desc)"),
     "eb16cb16-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMFaceArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMFACE FAR *element)"),
     "eb16cb17-d271-11ce-ac48-0000c03825a1"),
    ("IDirect3DRMAnimationArray", "IUnknown",
     array("HRESULT GetElement(DWORD index, LPDIRECT3DRMANIMATION2 FAR *element)"),
     "d5f1cae0-4bd7-11d1-b974-0060083e45f3"),
    ("IDirect3DRMPicked2Array", "IUnknown",
     array("HRESULT GetPick(DWORD index, LPDIRECT3DRMVISUAL FAR *visual, "
           "LPDIRECT3DRMFRAMEARRAY FAR *frame_array, LPD3DRMPICKDESC2 pick_desc)"),
     "4516ec7b-8f20-11d0-9b6d-0000c0781bc3"),
]

RM_IFACES = [
    ("IDirect3DRM", "IUnknown", d3drm(1), "2bc49361-8327-11cf-ac4a-0000c03825a1"),
    ("IDirect3DRM2", "IUnknown", d3drm(2), "4516ecc8-8f20-11d0-9b6d-0000c0781bc3"),
    ("IDirect3DRM3", "IUnknown", d3drm(3), "4516ec83-8f20-11d0-9b6d-0000c0781bc3"),
]

WIN_IFACES = [
    ("IDirect3DRMWinDevice", "IDirect3DRMObject", WINDEVICE,
     "c5016cc0-d273-11ce-ac48-0000c03825a1"),
]

# The class IDs of the objects (IDirect3DRM::CreateObject).
CLSIDS = [
    ("CLSID_CDirect3DRM", "4516ec41-8f20-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMDevice", "4fa3568e-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMViewport", "4fa3568f-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMFrame", "4fa35690-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMMesh", "4fa35691-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMMeshBuilder", "4fa35692-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMFace", "4fa35693-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMLight", "4fa35694-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMTexture", "4fa35695-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMWrap", "4fa35696-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMMaterial", "4fa35697-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMAnimation", "4fa35698-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMAnimationSet", "4fa35699-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMUserVisual", "4fa3569a-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMShadow", "4fa3569b-623f-11cf-ac4a-0000c03825a1"),
    ("CLSID_CDirect3DRMViewportInterpolator", "0de9eaa1-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMFrameInterpolator", "0de9eaa2-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMMeshInterpolator", "0de9eaa3-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMLightInterpolator", "0de9eaa6-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMMaterialInterpolator", "0de9eaa7-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMTextureInterpolator", "0de9eaa8-3b84-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMProgressiveMesh", "4516ec40-8f20-11d0-9b6d-0000c0781bc3"),
    ("CLSID_CDirect3DRMClippedVisual", "5434e72d-6d66-11d1-bb0b-0000f875865a"),
]

ARG_RE = re.compile(r"^(.*?)([A-Za-z_][A-Za-z0-9_]*)$")


def parse(method):
    """Splits "TYPE Name(args)" into the type, the name and the arguments."""
    head, args = method.split("(", 1)
    args = args.rstrip(")").strip()
    ret, name = head.rsplit(" ", 1)
    if ret.endswith("*"):
        ret, name = ret, name
    if name.startswith("*"):
        ret, name = ret + " *", name[1:]
    arglist = [a.strip() for a in args.split(",")] if args else []
    return ret.strip(), name, arglist


def methods_of(name, table):
    """Gives all the methods of an interface, its bases first."""
    by = {n: (b, m) for n, b, m, _ in table}
    by.update({n: (b, m) for n, b, m, _ in OBJ_IFACES})
    out = []
    n = name
    chain = []
    while n != "IUnknown":
        chain.append(n)
        n = by[n][0]
    out += UNKNOWN
    for n in reversed(chain):
        out += by[n][1]
    return out


def emit_iface(o, name, table):
    """Writes the declaration and the C macros of one interface."""
    base = {n: b for n, b, _, _ in table}[name]
    o.append("#undef INTERFACE")
    o.append("#define INTERFACE %s" % name)
    o.append("DECLARE_INTERFACE_(%s, %s) {" % (name, base))
    ms = methods_of(name, table)
    for m in ms:
        ret, mname, args = parse(m)
        if args:
            a = "THIS_ " + ", ".join(args)
        else:
            a = "THIS"
        if ret == "HRESULT":
            o.append("  STDMETHOD(%s)(%s) PURE;" % (mname, a))
        else:
            o.append("  STDMETHOD_(%s, %s)(%s) PURE;" % (ret, mname, a))
    o.append("};")
    o.append("#undef INTERFACE")
    o.append("")
    o.append("#if !defined(__cplusplus) || defined(CINTERFACE)")
    for m in ms:
        _, mname, args = parse(m)
        names = ["a%d" % i for i in range(len(args))]
        params = ", ".join(["p"] + names)
        call = ", ".join(["p"] + names)
        o.append("#define %s_%s(%s) (p)->lpVtbl->%s(%s)" % (name, mname, params, mname, call))
    o.append("#endif")
    o.append("")


def pointer_names(name):
    """Gives the LP name of an interface (IDirect3DRMFrame3 -> LPDIRECT3DRMFRAME3)."""
    return "LP" + name[1:].upper()


def guid_lines(items, prefix):
    """Writes the DEFINE_GUID lines."""
    return ["DEFINE_GUID(%s%s, %s);" % (prefix, n, guid(g)) for n, g in items]


HEAD = """/* %s - %s, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Direct3D retained mode API
 * reference. tools/gen-d3drm.py writes this file: change the script,
 * not this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
"""


def write_obj():
    """Writes include/d3drmobj.h."""
    o = [HEAD % ("d3drmobj.h", "the object interfaces of Direct3D retained mode of\n * DirectX 3 to 7")]
    o += ["#ifndef _D3DRMOBJ_H_", "#define _D3DRMOBJ_H_", "", '#include "d3d.h"',
          '#include "d3drmdef.h"', "", "#ifdef __cplusplus", 'extern "C" {', "#endif", ""]
    o.append("/* The interface IDs. */")
    o += guid_lines([(n, g) for n, _, _, g in OBJ_IFACES], "IID_")
    o.append("")
    o.append("/* The class IDs of IDirect3DRM::CreateObject. */")
    o += guid_lines(CLSIDS, "")
    o.append("")
    o.append("/* The interface types. */")
    for n, _, _, _ in OBJ_IFACES + RM_IFACES:
        o.append("typedef struct %s FAR *%s;" % (n, pointer_names(n)))
    o.append("typedef LPDIRECT3DRMOBJECT FAR *LPLPDIRECT3DRMOBJECT;")
    o.append("")
    o.append("/* The callbacks. */")
    o += [
        "typedef void(CDECL *D3DRMOBJECTCALLBACK)(LPDIRECT3DRMOBJECT obj, LPVOID arg);",
        "typedef void(CDECL *D3DRMFRAMEMOVECALLBACK)(LPDIRECT3DRMFRAME obj, LPVOID arg, "
        "D3DVALUE delta);",
        "typedef void(CDECL *D3DRMFRAME3MOVECALLBACK)(LPDIRECT3DRMFRAME3 obj, LPVOID arg, "
        "D3DVALUE delta);",
        "typedef void(CDECL *D3DRMUPDATECALLBACK)(LPDIRECT3DRMDEVICE obj, LPVOID arg, "
        "int count, LPD3DRECT rects);",
        "typedef void(CDECL *D3DRMDEVICE3UPDATECALLBACK)(LPDIRECT3DRMDEVICE3 obj, LPVOID arg, "
        "int count, LPD3DRECT rects);",
        "typedef int(CDECL *D3DRMUSERVISUALCALLBACK)(LPDIRECT3DRMUSERVISUAL obj, LPVOID arg, "
        "D3DRMUSERVISUALREASON reason, LPDIRECT3DRMDEVICE dev, LPDIRECT3DRMVIEWPORT view);",
        "typedef HRESULT(CDECL *D3DRMLOADTEXTURECALLBACK)(char FAR *tex_name, void FAR *arg, "
        "LPDIRECT3DRMTEXTURE FAR *texture);",
        "typedef HRESULT(CDECL *D3DRMLOADTEXTURE3CALLBACK)(char FAR *tex_name, void FAR *arg, "
        "LPDIRECT3DRMTEXTURE3 FAR *texture);",
        "typedef void(CDECL *D3DRMLOADCALLBACK)(LPDIRECT3DRMOBJECT object, REFIID objectguid, "
        "LPVOID arg);",
        "typedef HRESULT(CDECL *D3DRMDOWNSAMPLECALLBACK)(LPDIRECT3DRMTEXTURE3 texture, "
        "LPVOID arg, LPDIRECTDRAWSURFACE src, LPDIRECTDRAWSURFACE dst);",
        "typedef HRESULT(CDECL *D3DRMVALIDATIONCALLBACK)(LPDIRECT3DRMTEXTURE3 texture, "
        "LPVOID arg, DWORD flags, DWORD count, LPRECT rects);",
    ]
    o.append("")
    for n, _, _, _ in OBJ_IFACES:
        emit_iface(o, n, OBJ_IFACES)
    o += ["#ifdef __cplusplus", "}", "#endif", "", "#endif", ""]
    return o


def write_rm():
    """Writes include/d3drm.h."""
    o = [HEAD % ("d3drm.h", "Direct3D retained mode of DirectX 3 to 7")]
    o += ["#ifndef __D3DRM_H__", "#define __D3DRM_H__", "", '#include "ddraw.h"',
          '#include "d3drmobj.h"', "", "#ifdef __cplusplus", 'extern "C" {', "#endif", ""]
    o.append("/* The interface IDs of the Direct3DRM object. */")
    o += guid_lines([(n, g) for n, _, _, g in RM_IFACES], "IID_")
    o.append("")
    o.append("/* Makes a Direct3DRM object and gives its IDirect3DRM interface. */")
    o.append("HRESULT WINAPI Direct3DRMCreate(LPDIRECT3DRM FAR *d3drm);")
    o.append("")
    o += ERRORS
    for n, _, _, _ in RM_IFACES:
        emit_iface(o, n, RM_IFACES)
    o += ["#ifdef __cplusplus", "}", "#endif", "", "#endif", ""]
    return o


def write_win():
    """Writes include/d3drmwin.h."""
    o = [HEAD % ("d3drmwin.h", "the window device of Direct3D retained mode")]
    o += ["#ifndef __D3DRMWIN_H__", "#define __D3DRMWIN_H__", "", '#include "d3drm.h"', "",
          "#ifdef __cplusplus", 'extern "C" {', "#endif", ""]
    o += guid_lines([(n, g) for n, _, _, g in WIN_IFACES], "IID_")
    o.append("")
    for n, _, _, _ in WIN_IFACES:
        o.append("typedef struct %s FAR *%s;" % (n, pointer_names(n)))
    o.append("")
    for n, _, _, _ in WIN_IFACES:
        emit_iface(o, n, WIN_IFACES)
    o += ["#ifdef __cplusplus", "}", "#endif", "", "#endif", ""]
    return o


ERRORS = [
    "/* The error codes. */",
    "#define D3DRM_OK DD_OK",
    "#define MAKE_D3DRMHRESULT(code) MAKE_HRESULT(1, 0x876, (code))",
] + ["#define D3DRMERR_%s MAKE_D3DRMHRESULT(%d)" % (n, 781 + i) for i, n in enumerate([
    "BADOBJECT", "BADTYPE", "BADALLOC", "FACEUSED", "NOTFOUND", "NOTDONEYET", "FILENOTFOUND",
    "BADFILE", "BADDEVICE", "BADVALUE", "BADMAJORVERSION", "BADMINORVERSION", "UNABLETOEXECUTE",
    "LIBRARYNOTFOUND", "INVALIDLIBRARY", "PENDING", "NOTENOUGHDATA", "REQUESTTOOLARGE",
    "REQUESTTOOSMALL", "CONNECTIONLOST", "LOADABORTED", "NOINTERNET", "BADCACHEFILE",
    "BOXNOTSET", "BADPMDATA", "CLIENTNOTREGISTERED", "NOTCREATEDFROMDDS", "NOSUCHKEY",
    "INCOMPATABLEKEY", "ELEMENTINUSE", "TEXTUREFORMATNOTFOUND", "NOTAGGREGATED"])] + [""]


# ---- The thunks of the library ----
#
# Each interface of an object kind has a vtable of thunks. A thunk finds
# the object of its interface pointer, changes the interface pointers of
# its arguments into objects, and calls the function of the library
# (rm_<kind>_<Method>). The methods of IUnknown and IDirect3DRMObject go
# to rm_obj_<Method>. The library writes an object into an output
# argument; the thunk gives the interface of the version of the output.

# The implemented interfaces: interface -> (kind, field of the interface).
IMPL = {
    "IDirect3DRM": ("d3drm", "if1"), "IDirect3DRM2": ("d3drm", "if2"),
    "IDirect3DRM3": ("d3drm", "if3"),
    "IDirect3DRMDevice": ("dev", "if1"), "IDirect3DRMDevice2": ("dev", "if2"),
    "IDirect3DRMDevice3": ("dev", "if3"), "IDirect3DRMWinDevice": ("dev", "ifw"),
    "IDirect3DRMViewport": ("vp", "if1"), "IDirect3DRMViewport2": ("vp", "if2"),
    "IDirect3DRMFrame": ("frame", "if1"), "IDirect3DRMFrame2": ("frame", "if2"),
    "IDirect3DRMFrame3": ("frame", "if3"),
    "IDirect3DRMMesh": ("mesh", "if1"),
    "IDirect3DRMMeshBuilder": ("mb", "if1"), "IDirect3DRMMeshBuilder2": ("mb", "if2"),
    "IDirect3DRMMeshBuilder3": ("mb", "if3"),
    "IDirect3DRMFace": ("face", "if1"), "IDirect3DRMFace2": ("face", "if2"),
    "IDirect3DRMLight": ("light", "if1"),
    "IDirect3DRMTexture": ("tex", "if1"), "IDirect3DRMTexture2": ("tex", "if2"),
    "IDirect3DRMTexture3": ("tex", "if3"),
    "IDirect3DRMWrap": ("wrap", "if1"),
    "IDirect3DRMMaterial": ("mat", "if1"), "IDirect3DRMMaterial2": ("mat", "if2"),
    "IDirect3DRMAnimation": ("anim", "if1"), "IDirect3DRMAnimation2": ("anim", "if2"),
    "IDirect3DRMAnimationSet": ("aset", "if1"), "IDirect3DRMAnimationSet2": ("aset", "if2"),
    "IDirect3DRMUserVisual": ("uvis", "if1"),
    "IDirect3DRMShadow": ("shadow", "if1"), "IDirect3DRMShadow2": ("shadow", "if2"),
    "IDirect3DRMClippedVisual": ("clip", "if1"),
    "IDirect3DRMProgressiveMesh": ("pmesh", "if1"),
    "IDirect3DRMInterpolator": ("ik", "ifi"),
}

# The kinds of the interpolators, and the object interfaces of each
# kind: a call of a method of these interfaces records a key.
IK_KINDS = [
    ("IK_VP", [("IDirect3DRMViewport", "ik1"), ("IDirect3DRMViewport2", "ik2")]),
    ("IK_FRAME", [("IDirect3DRMFrame", "ik1"), ("IDirect3DRMFrame2", "ik2"),
                  ("IDirect3DRMFrame3", "ik3")]),
    ("IK_MESH", [("IDirect3DRMMesh", "ik1")]),
    ("IK_LIGHT", [("IDirect3DRMLight", "ik1")]),
    ("IK_MAT", [("IDirect3DRMMaterial", "ik1"), ("IDirect3DRMMaterial2", "ik2")]),
    ("IK_TEX", [("IDirect3DRMTexture", "ik1"), ("IDirect3DRMTexture2", "ik2"),
                ("IDirect3DRMTexture3", "ik3")]),
]
# The methods that an interpolator records as keys.
KEYABLE = {
    "SetFront", "SetBack", "SetField", "SetPlane",
    "SetPosition", "SetRotation", "SetVelocity", "SetOrientation", "SetColor", "SetColorRGB",
    "SetSceneBackground", "SetSceneBackgroundRGB", "SetSceneFogColor", "SetSceneFogParams",
    "SetQuaternion",
    "Translate", "SetVertices", "SetGroupColor", "SetGroupColorRGB",
    "SetRange", "SetUmbra", "SetPenumbra", "SetConstantAttenuation", "SetLinearAttenuation",
    "SetQuadraticAttenuation",
    "SetDecalSize", "SetDecalOrigin", "SetDecalTransparentColor",
    "SetPower", "SetSpecular", "SetEmissive",
}

# The pointer types of the interfaces -> (kind, field).
PTR = {pointer_names(n): kf for n, kf in IMPL.items()}
PTR["LPDIRECT3DRMOBJECT"] = ("obj", None)
PTR["LPDIRECT3DRMVISUAL"] = ("obj", None)
ARRAYS = ["LPDIRECT3DRMDEVICEARRAY", "LPDIRECT3DRMVIEWPORTARRAY", "LPDIRECT3DRMFRAMEARRAY",
          "LPDIRECT3DRMVISUALARRAY", "LPDIRECT3DRMLIGHTARRAY", "LPDIRECT3DRMFACEARRAY",
          "LPDIRECT3DRMPICKEDARRAY", "LPDIRECT3DRMPICKED2ARRAY", "LPDIRECT3DRMANIMATIONARRAY",
          "LPDIRECT3DRMOBJECTARRAY"]
# The methods whose output array is optional.
OPTIONAL_ARRAY = {"AddFaces"}
# All the interface pointer types (an unknown one makes a stub).
ALL_PTR = set(pointer_names(n) for n, _, _, _ in OBJ_IFACES + RM_IFACES + WIN_IFACES)


def split_arg(a):
    """Splits "TYPE name" into the type and the name."""
    m = ARG_RE.match(a)
    return m.group(1).strip(), m.group(2)


def is_generic(method):
    """Gives 1 when a method is a method of IUnknown or IDirect3DRMObject."""
    return any(parse(x)[1] == method for x in UNKNOWN + OBJECT)


def thunk(iface, method, sigs, protos, impl=None, prefix="t_"):
    """Gives the C text of one thunk, and records the prototype of the
    library function that it calls. impl replaces the kind and the field
    of the interface (the key interfaces of the interpolators)."""
    kind, field = impl or IMPL[iface]
    ret, name, args = parse(method)
    if impl and not is_generic(name) and name not in KEYABLE:
        # A method of an interpolator that does not record keys.
        lines = ["/* %s::%s of an interpolator: not a key. */" % (iface, name)]
        params = ["%s *This" % iface] + ["%s a%d" % (split_arg(a)[0], i)
                                         for i, a in enumerate(args)]
        lines.append("static %s STDMETHODCALLTYPE %s%s_%s(%s) {" % (ret, prefix, iface, name,
                                                                    ", ".join(params)))
        lines.append("  (void)This;")
        for i in range(len(args)):
            lines.append("  (void)a%d;" % i)
        lines.append("  return %s;" % ("D3DRMERR_BADOBJECT" if ret == "HRESULT" else "0"))
        lines.append("}")
        return "\n".join(lines)
    params = ["%s *This" % iface]
    pre, call, post = [], [], []
    stub = False
    for i, a in enumerate(args):
        t, n = split_arg(a)
        params.append("%s a%d" % (t, i))
        base = t.replace(" FAR *", "").replace(" *", "").strip()
        out = base != t and base in ALL_PTR | set(ARRAYS)
        if t in PTR or (t == "LPUNKNOWN" and n in ("visual", "object")):
            k, _ = PTR.get(t, ("obj", None))
            ctype = "rm_obj" if k == "obj" else "rm_" + k
            pre.append("  %s *x%d = (%s *)rm_from(a%d, RM_KIND_%s);" % (ctype, i, ctype, i,
                                                                      k.upper()))
            pre.append("  if (a%d && !x%d)" % (i, i))
            pre.append("    return %s;" % ("D3DRMERR_BADOBJECT" if ret == "HRESULT" else "0"))
            call.append("x%d" % i)
            ptype = "%s *" % ctype
        elif out and base in PTR:
            k, f = PTR[base]
            ctype = "rm_obj" if k == "obj" else "rm_" + k
            pre.append("  %s *x%d = NULL;" % (ctype, i))
            pre.append("  if (!a%d)" % i)
            pre.append("    return %s;" % ("D3DRMERR_BADVALUE" if ret == "HRESULT" else "0"))
            call.append("&x%d" % i)
            if k == "obj":
                post.append("  *a%d = (%s)(x%d ? x%d->iface : NULL);" % (i, base, i, i))
            else:
                post.append("  *a%d = x%d ? &x%d->%s : NULL;" % (i, i, i, f))
            ptype = "%s **" % ctype
        elif out and base in ARRAYS and name in OPTIONAL_ARRAY:
            # The program can give NULL: the library gives no array.
            pre.append("  rm_array *x%d = NULL;" % i)
            call.append("a%d ? &x%d : NULL" % (i, i))
            post.append("  if (a%d)" % i)
            post.append("    *a%d = (%s)(x%d ? (void *)&x%d->iface : NULL);" % (i, base, i, i))
            ptype = "rm_array **"
        elif out and base in ARRAYS:
            pre.append("  rm_array *x%d = NULL;" % i)
            pre.append("  if (!a%d)" % i)
            pre.append("    return D3DRMERR_BADVALUE;")
            call.append("&x%d" % i)
            post.append("  *a%d = (%s)(x%d ? (void *)&x%d->iface : NULL);" % (i, base, i, i))
            ptype = "rm_array **"
        elif base in ALL_PTR or t in ALL_PTR:
            stub = True
            call.append("a%d" % i)
            ptype = t
        else:
            call.append("a%d" % i)
            ptype = t
        sigs.append(ptype)
    lines = ["/* %s::%s%s. */" % (iface, name, " of an interpolator (a key)" if impl else "")]
    lines.append("static %s STDMETHODCALLTYPE %s%s_%s(%s) {" % (ret, prefix, iface, name,
                                                               ", ".join(params)))
    me = "RM_SELF(This, rm_%s, %s)" % (kind, field)
    if is_generic(name):
        target = "rm_obj_" + name
        selfarg = "&%s->hdr" % me
        selftype = "rm_obj *"
    else:
        target = "rm_%s_%s" % (kind, name)
        selfarg = me
        selftype = "rm_%s *" % kind
    if stub:
        lines.append("  (void)This;")
        for i in range(len(args)):
            lines.append("  (void)a%d;" % i)
        if ret == "HRESULT":
            lines.append("  return E_NOTIMPL;")
        else:
            lines.append("  return 0;")
        lines.append("}")
        return "\n".join(lines)
    psig = ", ".join([selftype] + sigs)
    key = target
    if key in protos and protos[key][1] != (ret, psig):
        # A version with an other signature: use a function of the same
        # signature, or a new function with the number of the version.
        same = [k for k, v in protos.items()
                if k.startswith(target) and k[len(target):].isdigit() and v[1] == (ret, psig)]
        target = same[0] if same else "%s%s" % (target, field[2:])
        key = target
    protos.setdefault(key, (target, (ret, psig)))
    lines += pre
    callstr = "%s(%s)" % (target, ", ".join([selfarg] + call))
    if post:
        lines.append("  %s r = %s;" % (ret, callstr))
        lines += post
        lines.append("  return r;")
    else:
        lines.append("  return %s;" % callstr)
    lines.append("}")
    return "\n".join(lines)


def write_thunks():
    """Writes src/d3drm/thunks.c and src/d3drm/thunks.h."""
    protos = {}
    body = []
    vt = []
    reg = []
    for iface, (kind, field) in IMPL.items():
        table = RM_IFACES if iface.startswith("IDirect3DRM") and iface[11:].lstrip("23") == "" \
            else (WIN_IFACES if iface == "IDirect3DRMWinDevice" else OBJ_IFACES)
        names = []
        for m in methods_of(iface, table):
            body.append(thunk(iface, m, [], protos))
            body.append("")
            names.append("t_%s_%s" % (iface, parse(m)[1]))
        vt.append("/* The vtable of %s. */" % iface)
        vt.append("static const %sVtbl %s_vtbl = {" % (iface, iface))
        vt += ["    %s," % n for n in names]
        vt.append("};")
        vt.append("")
        for k in ([ik for ik, _ in IK_KINDS] if kind == "ik" else [kind.upper()]):
            reg.append("    {&%s_vtbl, RM_KIND_%s, offsetof(rm_%s, %s), &IID_%s}," % (
                iface, k, kind, field, iface))
    done = set()
    for ik, ifaces in IK_KINDS:
        for iface, field in ifaces:
            if iface not in done:
                done.add(iface)
                names = []
                for m in methods_of(iface, OBJ_IFACES):
                    body.append(thunk(iface, m, [], protos, ("ik", field), "k_"))
                    body.append("")
                    names.append("k_%s_%s" % (iface, parse(m)[1]))
                vt.append("/* The vtable of %s of an interpolator. */" % iface)
                vt.append("static const %sVtbl k_%s_vtbl = {" % (iface, iface))
                vt += ["    %s," % n for n in names]
                vt.append("};")
                vt.append("")
            reg.append("    {&k_%s_vtbl, RM_KIND_%s, offsetof(rm_ik, %s), &IID_%s}," % (
                iface, ik, field, iface))
    c = [(HEAD % ("thunks.c", "the vtables of Direct3D retained mode")).replace(
        "Written for softgfx from the published Direct3D retained mode API\n * reference. ", ""),
         '#include "d3drm_int.h"', ""]
    c += body + vt
    c.append("/* All the vtables, their kinds, the places of their interfaces and")
    c.append(" * their IIDs. */")
    c.append("const rm_vtbl_entry rm_vtbls[] = {")
    c += reg
    c.append("    {NULL, 0, 0, NULL}};")
    c.append("")
    c.append("/* Puts the vtables of the interfaces into an object of a kind. */")
    c.append("void rm_set_vtbls(rm_obj *o) {")
    c.append("  int i;")
    c.append("  for (i = 0; rm_vtbls[i].vtbl; i++)")
    c.append("    if (rm_vtbls[i].kind == o->kind)")
    c.append("      *(const void **)((char *)o + rm_vtbls[i].offset) = rm_vtbls[i].vtbl;")
    c.append("}")
    c.append("")
    h = [(HEAD % ("thunks.h", "the functions that the thunks call")).replace(
        "Written for softgfx from the published Direct3D retained mode API\n * reference. ", ""),
         "#ifndef SGFX_D3DRM_THUNKS_H", "#define SGFX_D3DRM_THUNKS_H", ""]
    for key in sorted(protos):
        target, (ret, psig) = protos[key]
        h.append("%s %s(%s);" % (ret, target, psig))
    h += ["", "#endif", ""]
    with open("src/d3drm/thunks.c", "w") as f:
        f.write("\n".join(c))
    with open("src/d3drm/thunks.h", "w") as f:
        f.write("\n".join(h))


def main():
    """Writes the three headers and the thunks of the library."""
    for path, lines in (("include/d3drmobj.h", write_obj()), ("include/d3drm.h", write_rm()),
                        ("include/d3drmwin.h", write_win())):
        with open(path, "w") as f:
            f.write("\n".join(lines))
    write_thunks()
    return 0


if __name__ == "__main__":
    sys.exit(main())
