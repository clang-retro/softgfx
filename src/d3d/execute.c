/* execute.c - the execute buffers of Direct3D (DirectX 3 and 5):
 * IDirect3DExecuteBuffer and the interpreter of the instructions.
 *
 * D3DOP_PROCESSVERTICES transforms and lights the vertices on the CPU
 * and keeps them in the vertex array of the device as screen vertices
 * (D3DTLVERTEX). The draw instructions then draw these screen vertices
 * with the screen vertex path of the device.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives the object of an IDirect3DExecuteBuffer pointer. */
#define EB(p) ((d3d_exec *)(void *)(p))

/* ---- IDirect3DExecuteBuffer ---- */

static HRESULT STDMETHODCALLTYPE eb_QueryInterface(IDirect3DExecuteBuffer FAR *This, REFIID riid,
                                                   LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DExecuteBuffer)) {
    EB(This)->ref++;
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE eb_AddRef(IDirect3DExecuteBuffer FAR *This) {
  return ++EB(This)->ref;
}

/* Removes a reference. After the last one, frees the buffer and removes
 * its reference to the device. */
static ULONG STDMETHODCALLTYPE eb_Release(IDirect3DExecuteBuffer FAR *This) {
  d3d_exec *eb = EB(This);
  ULONG r = --eb->ref;
  if (r)
    return r;
  eb->dev->iface.lpVtbl->Release(&eb->dev->iface);
  free(eb->data);
  free(eb);
  return 0;
}

/* The buffer is ready when it is made. */
static HRESULT STDMETHODCALLTYPE eb_Initialize(IDirect3DExecuteBuffer FAR *This,
                                               LPDIRECT3DDEVICE dev, LPD3DEXECUTEBUFFERDESC d) {
  (void)This;
  (void)dev;
  (void)d;
  return DDERR_ALREADYINITIALIZED;
}

/* Gives the memory of the buffer. */
static HRESULT STDMETHODCALLTYPE eb_Lock(IDirect3DExecuteBuffer FAR *This,
                                         LPD3DEXECUTEBUFFERDESC d) {
  d3d_exec *eb = EB(This);
  if (!d || d->dwSize < sizeof(D3DEXECUTEBUFFERDESC))
    return DDERR_INVALIDPARAMS;
  if (eb->locked)
    return D3DERR_EXECUTE_LOCKED;
  eb->locked = 1;
  d->dwFlags = D3DDEB_BUFSIZE | D3DDEB_CAPS | D3DDEB_LPDATA;
  d->dwCaps = D3DDEBCAPS_SYSTEMMEMORY;
  d->dwBufferSize = eb->size;
  d->lpData = eb->data;
  return D3D_OK;
}

/* Ends a Lock. */
static HRESULT STDMETHODCALLTYPE eb_Unlock(IDirect3DExecuteBuffer FAR *This) {
  d3d_exec *eb = EB(This);
  if (!eb->locked)
    return D3DERR_EXECUTE_NOT_LOCKED;
  eb->locked = 0;
  return D3D_OK;
}

/* Sets the positions of the vertices and the instructions. */
static HRESULT STDMETHODCALLTYPE eb_SetExecuteData(IDirect3DExecuteBuffer FAR *This,
                                                   LPD3DEXECUTEDATA d) {
  d3d_exec *eb = EB(This);
  if (!d || d->dwSize < sizeof(D3DEXECUTEDATA))
    return DDERR_INVALIDPARAMS;
  if ((d->dwVertexCount && (d->dwVertexOffset > eb->size ||
                            d->dwVertexCount > (eb->size - d->dwVertexOffset) / 32)) ||
      d->dwInstructionOffset > eb->size ||
      d->dwInstructionLength > eb->size - d->dwInstructionOffset)
    return DDERR_INVALIDPARAMS;
  eb->ed = *d;
  eb->ed.dwSize = sizeof(eb->ed);
  return D3D_OK;
}

/* Gives the execute data, with the status of the last Execute. */
static HRESULT STDMETHODCALLTYPE eb_GetExecuteData(IDirect3DExecuteBuffer FAR *This,
                                                   LPD3DEXECUTEDATA d) {
  if (!d || d->dwSize < sizeof(D3DEXECUTEDATA))
    return DDERR_INVALIDPARAMS;
  *d = EB(This)->ed;
  return D3D_OK;
}

/* Not supported (DirectX 5 does not support it too). */
static HRESULT STDMETHODCALLTYPE eb_Validate(IDirect3DExecuteBuffer FAR *This, LPDWORD offset,
                                             LPD3DVALIDATECALLBACK cb, LPVOID ctx, DWORD res) {
  (void)This;
  (void)offset;
  (void)cb;
  (void)ctx;
  (void)res;
  return DDERR_UNSUPPORTED;
}

/* softgfx does not change the buffer: nothing to do. */
static HRESULT STDMETHODCALLTYPE eb_Optimize(IDirect3DExecuteBuffer FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return D3D_OK;
}

static const IDirect3DExecuteBufferVtbl eb_vtbl = {
    eb_QueryInterface, eb_AddRef,          eb_Release,         eb_Initialize, eb_Lock,
    eb_Unlock,         eb_SetExecuteData,  eb_GetExecuteData,  eb_Validate,   eb_Optimize};

/* Gives the execute buffer of an interface pointer, or NULL. */
d3d_exec *d3d_exec_from(const void FAR *p) {
  const IDirect3DExecuteBuffer FAR *i = (const IDirect3DExecuteBuffer FAR *)p;
  if (!i || i->lpVtbl != (const void *)&eb_vtbl)
    return NULL;
  return EB(i);
}

/* Makes an execute buffer for dev. */
HRESULT d3d_exec_create(d3d_device *dev, const D3DEXECUTEBUFFERDESC *desc,
                        LPDIRECT3DEXECUTEBUFFER FAR *out) {
  d3d_exec *eb;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!desc || desc->dwSize < sizeof(D3DEXECUTEBUFFERDESC) || !(desc->dwFlags & D3DDEB_BUFSIZE) ||
      !desc->dwBufferSize)
    return DDERR_INVALIDPARAMS;
  if (desc->dwBufferSize > 0x01000000UL)
    return D3DERR_EXECUTE_CREATE_FAILED;
  eb = (d3d_exec *)calloc(1, sizeof(*eb));
  if (!eb)
    return E_OUTOFMEMORY;
  eb->data = (BYTE *)calloc(1, desc->dwBufferSize);
  if (!eb->data) {
    free(eb);
    return E_OUTOFMEMORY;
  }
  eb->iface.lpVtbl = (void *)&eb_vtbl; /* const in some headers only */
  eb->ref = 1;
  eb->dev = dev;
  eb->size = desc->dwBufferSize;
  eb->ed.dwSize = sizeof(eb->ed);
  dev->iface.lpVtbl->AddRef(&dev->iface);
  *out = &eb->iface;
  return D3D_OK;
}

/* ---- Transform and lighting on the CPU ---- */

/* The data that D3DOP_PROCESSVERTICES uses. */
typedef struct pv_state {
  D3DMATRIX wv;  /* world * view */
  D3DMATRIX wvp; /* world * view * projection */
  D3DVIEWPORT2 vp;
  /* Lighting: the lights in view space. */
  int lit;
  int nlights;
  struct {
    d3d_lightinfo l;
    float pos[3], dir[3]; /* dir points from the light */
  } lights[D3D_MAX_LIGHTS];
  D3DMATERIAL7 mat;
  float ambient[3];
  /* Vertex fog. */
  DWORD fog_mode;
  float fog_start, fog_end, fog_density;
  /* The clip codes of the processed vertices. */
  DWORD clip_and, clip_or;
  int extents;
  float minx, miny, maxx, maxy;
} pv_state;

/* Gives the float of a DWORD state. */
static float dw_float(DWORD v) {
  float f;
  uint32_t u = (uint32_t)v;
  memcpy(&f, &u, sizeof(f));
  return f;
}

/* Transforms the point p (w = 1) by m. */
static void xform_point(float out[4], const D3DMATRIX *m, const float p[3]) {
  const float *a = &m->_11;
  int j;
  for (j = 0; j < 4; j++)
    out[j] = p[0] * a[j] + p[1] * a[4 + j] + p[2] * a[8 + j] + a[12 + j];
}

/* Transforms the direction d (w = 0) by m. */
static void xform_dir(float out[3], const D3DMATRIX *m, const float d[3]) {
  const float *a = &m->_11;
  int j;
  for (j = 0; j < 3; j++)
    out[j] = d[0] * a[j] + d[1] * a[4 + j] + d[2] * a[8 + j];
}

/* Makes v a unit vector. */
static void normalize(float v[3]) {
  float l = (float)sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (l > 0.0f) {
    v[0] /= l;
    v[1] /= l;
    v[2] /= l;
  }
}

/* Gives the dot product of a and b. */
static float dot(const float a[3], const float b[3]) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* Gives the color value c (0 to 1) as 0 to 255. */
static DWORD byte_of(float c) {
  if (c <= 0.0f)
    return 0;
  if (c >= 1.0f)
    return 255;
  return (DWORD)(c * 255.0f + 0.5f);
}

/* Prepares the transforms, the lights and the fog for a
 * D3DOP_PROCESSVERTICES instruction or ProcessVertices, with the
 * viewport vp. */
static void pv_prepare(pv_state *ps, d3d_device *dev, const D3DVIEWPORT2 *vp) {
  d3d_lightinfo li[D3D_MAX_LIGHTS];
  DWORD amb = d3d_device_ambient(dev);
  int n, i;
  d3d_mat_mul(&ps->wv, &dev->world, &dev->view);
  d3d_mat_mul(&ps->wvp, &ps->wv, &dev->proj);
  ps->vp = *vp;
  if (ps->vp.dvClipWidth == 0.0f)
    ps->vp.dvClipWidth = 2.0f;
  if (ps->vp.dvClipHeight == 0.0f)
    ps->vp.dvClipHeight = 2.0f;
  ps->lit = d3d_device_material(dev, &ps->mat);
  if (dev->dx7 && !dev->rs[D3DRENDERSTATE_LIGHTING])
    ps->lit = 0;
  ps->ambient[0] = (float)((amb >> 16) & 0xFF) / 255.0f;
  ps->ambient[1] = (float)((amb >> 8) & 0xFF) / 255.0f;
  ps->ambient[2] = (float)(amb & 0xFF) / 255.0f;
  n = d3d_device_lights(dev, li);
  for (i = 0; i < n; i++) {
    float t[4];
    ps->lights[i].l = li[i];
    xform_point(t, &dev->view, li[i].pos);
    ps->lights[i].pos[0] = t[0];
    ps->lights[i].pos[1] = t[1];
    ps->lights[i].pos[2] = t[2];
    xform_dir(ps->lights[i].dir, &dev->view, li[i].dir);
    normalize(ps->lights[i].dir);
  }
  ps->nlights = n;
  if (dev->dx7) {
    ps->fog_mode = dev->rs[D3DRENDERSTATE_FOGVERTEXMODE];
    ps->fog_start = dw_float(dev->rs[D3DRENDERSTATE_FOGSTART]);
    ps->fog_end = dw_float(dev->rs[D3DRENDERSTATE_FOGEND]);
    ps->fog_density = dw_float(dev->rs[D3DRENDERSTATE_FOGDENSITY]);
  } else {
    ps->fog_mode = dev->ls[D3DLIGHTSTATE_FOGMODE];
    ps->fog_start = dw_float(dev->ls[D3DLIGHTSTATE_FOGSTART]);
    ps->fog_end = dw_float(dev->ls[D3DLIGHTSTATE_FOGEND]);
    ps->fog_density = dw_float(dev->ls[D3DLIGHTSTATE_FOGDENSITY]);
  }
}

/* Lights a vertex at the view-space position p with the view-space unit
 * normal n. Gives the color and the specular color (without alpha). */
static void pv_light(const pv_state *ps, const float p[3], const float n[3], DWORD *color,
                     DWORD *spec) {
  const D3DMATERIAL7 *m = &ps->mat;
  float diff[3] = {0, 0, 0}, sp[3] = {0, 0, 0}, amb[3], v[3];
  int i, k;
  memcpy(amb, ps->ambient, sizeof(amb));
  v[0] = -p[0];
  v[1] = -p[1];
  v[2] = -p[2];
  normalize(v);
  for (i = 0; i < ps->nlights; i++) {
    const d3d_lightinfo *l = &ps->lights[i].l;
    float L[3], atten = 1.0f, nl;
    if (l->type == D3DLIGHT_DIRECTIONAL) {
      L[0] = -ps->lights[i].dir[0];
      L[1] = -ps->lights[i].dir[1];
      L[2] = -ps->lights[i].dir[2];
    } else {
      float d;
      L[0] = ps->lights[i].pos[0] - p[0];
      L[1] = ps->lights[i].pos[1] - p[1];
      L[2] = ps->lights[i].pos[2] - p[2];
      d = (float)sqrt(dot(L, L));
      if (l->range > 0.0f && d > l->range)
        continue;
      if (d > 0.0f) {
        L[0] /= d;
        L[1] /= d;
        L[2] /= d;
      }
      if (l->att[0] != 0.0f || l->att[1] != 0.0f || l->att[2] != 0.0f) {
        float a = l->att[0] + l->att[1] * d + l->att[2] * d * d;
        atten = a > 0.0f ? 1.0f / a : 1.0f;
      }
      if (l->type == D3DLIGHT_SPOT) {
        float c = -dot(L, ps->lights[i].dir);
        float cphi = (float)cos(l->phi * 0.5f), ctheta = (float)cos(l->theta * 0.5f);
        if (c <= cphi)
          continue;
        if (c < ctheta && ctheta > cphi) {
          float f = (c - cphi) / (ctheta - cphi);
          if (l->falloff > 0.0f && l->falloff != 1.0f)
            f = (float)pow(f, l->falloff);
          atten *= f;
        }
      }
    }
    for (k = 0; k < 3; k++)
      amb[k] += l->ambient[k] * atten;
    nl = dot(n, L);
    if (nl <= 0.0f)
      continue;
    for (k = 0; k < 3; k++)
      diff[k] += l->diffuse[k] * nl * atten;
    if (m->power > 0.0f) {
      float h[3], nh;
      h[0] = L[0] + v[0];
      h[1] = L[1] + v[1];
      h[2] = L[2] + v[2];
      normalize(h);
      nh = dot(n, h);
      if (nh > 0.0f) {
        float s = (float)pow(nh, m->power) * atten;
        for (k = 0; k < 3; k++)
          sp[k] += l->specular[k] * s;
      }
    }
  }
  *color = (byte_of(m->diffuse.a) << 24) |
           (byte_of(m->emissive.r + amb[0] * m->ambient.r + diff[0] * m->diffuse.r) << 16) |
           (byte_of(m->emissive.g + amb[1] * m->ambient.g + diff[1] * m->diffuse.g) << 8) |
           byte_of(m->emissive.b + amb[2] * m->ambient.b + diff[2] * m->diffuse.b);
  *spec = (byte_of(sp[0] * m->specular.r) << 16) | (byte_of(sp[1] * m->specular.g) << 8) |
          byte_of(sp[2] * m->specular.b);
}

/* Gives the fog value (0 is full fog, 255 is no fog) for the view-space
 * distance z. */
static DWORD pv_fog(const pv_state *ps, float z) {
  float f;
  switch (ps->fog_mode) {
  case D3DFOG_LINEAR:
    f = ps->fog_end != ps->fog_start ? (ps->fog_end - z) / (ps->fog_end - ps->fog_start) : 1.0f;
    break;
  case D3DFOG_EXP:
    f = (float)exp(-ps->fog_density * z);
    break;
  case D3DFOG_EXP2:
    f = (float)exp(-(ps->fog_density * z) * (ps->fog_density * z));
    break;
  default:
    return 255;
  }
  return byte_of(f);
}

/* Gives the clip code of the clip-space point c. */
static DWORD pv_clip(const D3DVIEWPORT2 *vp, const float c[4]) {
  DWORD code = 0;
  float w = c[3];
  if (c[0] < vp->dvClipX * w)
    code |= D3DCLIP_LEFT;
  if (c[0] > (vp->dvClipX + vp->dvClipWidth) * w)
    code |= D3DCLIP_RIGHT;
  if (c[1] > vp->dvClipY * w)
    code |= D3DCLIP_TOP;
  if (c[1] < (vp->dvClipY - vp->dvClipHeight) * w)
    code |= D3DCLIP_BOTTOM;
  if (c[2] < 0.0f)
    code |= D3DCLIP_FRONT;
  if (c[2] > w)
    code |= D3DCLIP_BACK;
  return code;
}

/* Converts the clip-space point c to the screen position out (x, y, z
 * and 1/w) in the viewport of ps. Adds the clip code to ps. */
static void pv_screen(pv_state *ps, const float c[4], float out[4]) {
  DWORD code = pv_clip(&ps->vp, c);
  float rhw = c[3] != 0.0f ? 1.0f / c[3] : 1.0f, sx, sy;
  ps->clip_and &= code;
  ps->clip_or |= code;
  sx = (float)ps->vp.dwX + (c[0] * rhw - ps->vp.dvClipX) * (float)ps->vp.dwWidth / ps->vp.dvClipWidth;
  sy = (float)ps->vp.dwY +
       (ps->vp.dvClipY - c[1] * rhw) * (float)ps->vp.dwHeight / ps->vp.dvClipHeight;
  out[0] = sx;
  out[1] = sy;
  out[2] = ps->vp.dvMinZ + c[2] * rhw * (ps->vp.dvMaxZ - ps->vp.dvMinZ);
  out[3] = rhw;
  if (!code) {
    if (sx < ps->minx)
      ps->minx = sx;
    if (sx > ps->maxx)
      ps->maxx = sx;
    if (sy < ps->miny)
      ps->miny = sy;
    if (sy > ps->maxy)
      ps->maxy = sy;
    ps->extents = 1;
  }
}

/* Transforms (and lights, when light is 1) one vertex of the buffer to
 * the screen vertex out. */
static void pv_vertex(pv_state *ps, const BYTE *in, D3DTLVERTEX *out, int light) {
  float f[8], c[4], scr[4];
  DWORD color = 0xFFFFFFFFUL, spec = 0;
  memcpy(f, in, sizeof(f));
  xform_point(c, &ps->wvp, f);
  if (light) {
    if (ps->lit) {
      float ve[4], n[3];
      xform_point(ve, &ps->wv, f);
      xform_dir(n, &ps->wv, f + 3);
      normalize(n);
      pv_light(ps, ve, n, &color, &spec);
      spec |= pv_fog(ps, ve[2]) << 24;
    } else {
      float ve[4];
      xform_point(ve, &ps->wv, f);
      spec = pv_fog(ps, ve[2]) << 24;
    }
  } else {
    memcpy(&color, in + 16, sizeof(color));
    memcpy(&spec, in + 20, sizeof(spec));
  }
  pv_screen(ps, c, scr);
  out->sx = scr[0];
  out->sy = scr[1];
  out->sz = scr[2];
  out->rhw = scr[3];
  out->color = color;
  out->specular = spec;
  out->tu = f[6];
  out->tv = f[7];
}

/* Gives the writable address of the value p of the vertices at base. */
#define W(p) (base + ((p) - (const BYTE *)base))

/* Transforms (and lights when op has D3DVOP_LIGHT) count vertices of
 * src, from the vertex first, with the transforms and the current
 * viewport of dev. Writes them to dst (the format dst_fvf), from its
 * vertex dst_first. */
HRESULT d3d_process_vertices(d3d_device *dev, const d3d_vsrc *src, DWORD first, DWORD count,
                             DWORD op, BYTE *dst, DWORD dst_fvf, DWORD dst_first, DWORD flags) {
  pv_state ps;
  D3DVIEWPORT2 vp;
  d3d_vsrc out;
  BYTE *base;
  DWORD i, stride = d3d_fvf_size(dst_fvf);
  int light, copy = !(flags & D3DPV_DONOTCOPYDATA), t;
  if (!stride || !src->pos)
    return D3DERR_INVALIDVERTEXFORMAT;
  if (src->rhw || (dst_fvf & D3DFVF_POSITION_MASK) != D3DFVF_XYZRHW)
    return DDERR_INVALIDPARAMS;
  if (!dev->dx7 && !dev->cur)
    return D3DERR_NOCURRENTVIEWPORT;
  if (!dev->dx7 && !dev->cur->set)
    return D3DERR_VIEWPORTDATANOTSET;
  d3d_device_viewport(dev, &vp);
  base = dst + (size_t)dst_first * stride;
  d3d_vsrc_fvf(&out, dst_fvf, base, count);
  memset(&ps, 0, sizeof(ps));
  pv_prepare(&ps, dev, &vp);
  ps.clip_and = 0xFFFFFFFFUL;
  ps.minx = ps.miny = 1e30f;
  ps.maxx = ps.maxy = -1e30f;
  light = (op & D3DVOP_LIGHT) && src->normal && ps.lit;
  for (i = 0; i < count; i++) {
    DWORD k = first + i, color = 0xFFFFFFFFUL, spec = 0;
    float f[3], c[4], scr[4];
    memcpy(f, src->pos + (size_t)k * src->pos_stride, sizeof(f));
    xform_point(c, &ps.wvp, f);
    if (light) {
      float ve[4], n[3], nn[3];
      memcpy(nn, src->normal + (size_t)k * src->normal_stride, sizeof(nn));
      xform_point(ve, &ps.wv, f);
      xform_dir(n, &ps.wv, nn);
      normalize(n);
      pv_light(&ps, ve, n, &color, &spec);
      spec |= pv_fog(&ps, ve[2]) << 24;
    } else {
      if (src->diffuse)
        memcpy(&color, src->diffuse + (size_t)k * src->diffuse_stride, sizeof(color));
      if (src->specular)
        memcpy(&spec, src->specular + (size_t)k * src->specular_stride, sizeof(spec));
    }
    pv_screen(&ps, c, scr);
    memcpy(W(out.pos) + (size_t)i * stride, scr, sizeof(scr));
    if (out.diffuse && (light || (copy && src->diffuse)))
      memcpy(W(out.diffuse) + (size_t)i * stride, &color, sizeof(color));
    if (out.specular && (light || (copy && src->specular)))
      memcpy(W(out.specular) + (size_t)i * stride, &spec, sizeof(spec));
    for (t = 0; copy && t < out.ntex && t < src->ntex; t++) {
      int dim = out.tex_dim[t] < src->tex_dim[t] ? out.tex_dim[t] : src->tex_dim[t];
      memcpy(W(out.tex[t]) + (size_t)i * stride,
             src->tex[t] + (size_t)k * src->tex_stride[t], (size_t)dim * 4);
    }
  }
  dev->stats.dwVerticesProcessed += count;
  if (count && (op & D3DVOP_CLIP)) {
    dev->clip.dwStatus |= ps.clip_or & D3DSTATUS_CLIPUNIONALL;
    dev->clip.dwStatus = (dev->clip.dwStatus & ~D3DSTATUS_CLIPINTERSECTIONALL) |
                         ((ps.clip_and & D3DSTATUS_CLIPUNIONALL) << 12);
  }
  return D3D_OK;
}

/* Makes the vertex array of dev hold n vertices. Gives 0 on failure. */
static int pv_reserve(d3d_device *dev, DWORD n) {
  D3DTLVERTEX *p;
  if (n <= dev->ntlv)
    return 1;
  p = (D3DTLVERTEX *)realloc(dev->tlv, (size_t)n * sizeof(*p));
  if (!p)
    return 0;
  memset(p + dev->ntlv, 0, (size_t)(n - dev->ntlv) * sizeof(*p));
  dev->tlv = p;
  dev->ntlv = n;
  return 1;
}

/* ---- The interpreter ---- */

/* Runs a D3DOP_PROCESSVERTICES item. */
static HRESULT op_process(d3d_device *dev, d3d_exec *eb, d3d_viewport *vp,
                          const D3DPROCESSVERTICES *pv) {
  pv_state ps;
  DWORD i, op = pv->dwFlags & D3DPROCESSVERTICES_OPMASK;
  const BYTE *src;
  if ((DWORD)pv->wStart + pv->dwCount > eb->ed.dwVertexCount)
    return D3DERR_EXECUTE_FAILED;
  if (!pv_reserve(dev, (DWORD)pv->wDest + pv->dwCount))
    return E_OUTOFMEMORY;
  src = eb->data + eb->ed.dwVertexOffset + (size_t)pv->wStart * 32;
  if (op == D3DPROCESSVERTICES_COPY) {
    memcpy(&dev->tlv[pv->wDest], src, (size_t)pv->dwCount * 32);
    return D3D_OK;
  }
  memset(&ps, 0, sizeof(ps));
  pv_prepare(&ps, dev, &vp->vp);
  ps.clip_and = 0xFFFFFFFFUL;
  ps.minx = ps.miny = 1e30f;
  ps.maxx = ps.maxy = -1e30f;
  for (i = 0; i < pv->dwCount; i++)
    pv_vertex(&ps, src + (size_t)i * 32, &dev->tlv[pv->wDest + i],
              op == D3DPROCESSVERTICES_TRANSFORMLIGHT);
  dev->stats.dwVerticesProcessed += pv->dwCount;
  if (pv->dwCount) {
    D3DSTATUS *st = &eb->ed.dsStatus;
    st->dwStatus |= ps.clip_or & D3DSTATUS_CLIPUNIONALL;
    st->dwStatus = (st->dwStatus & ~D3DSTATUS_CLIPINTERSECTIONALL) |
                   ((ps.clip_and & D3DSTATUS_CLIPUNIONALL) << 12);
    if (!ps.clip_and)
      st->dwStatus &= ~D3DSTATUS_ZNOTVISIBLE;
    if ((pv->dwFlags & D3DPROCESSVERTICES_UPDATEEXTENTS) && ps.extents) {
      if ((LONG)ps.minx < st->drExtent.x1 || st->drExtent.x2 <= st->drExtent.x1)
        st->drExtent.x1 = (LONG)ps.minx;
      if ((LONG)ps.miny < st->drExtent.y1 || st->drExtent.y2 <= st->drExtent.y1)
        st->drExtent.y1 = (LONG)ps.miny;
      if ((LONG)ps.maxx + 1 > st->drExtent.x2)
        st->drExtent.x2 = (LONG)ps.maxx + 1;
      if ((LONG)ps.maxy + 1 > st->drExtent.y2)
        st->drExtent.y2 = (LONG)ps.maxy + 1;
    }
  }
  return D3D_OK;
}

/* Draws the screen vertices of the indices idx (n of them). */
static HRESULT draw_indexed(d3d_device *dev, D3DPRIMITIVETYPE pt, const WORD *idx, DWORD n) {
  DWORD i;
  for (i = 0; i < n; i++)
    if (idx[i] >= dev->ntlv)
      return D3DERR_EXECUTE_FAILED;
  if (!n)
    return D3D_OK;
  return d3d_device_draw(dev, pt, D3DVT_TLVERTEX, (const BYTE *)dev->tlv, dev->ntlv, idx, n, 0);
}

/* Gives a buffer for n indices: buf when it is large enough, or new
 * memory that the caller frees. */
static WORD *index_buffer(WORD *buf, size_t cap, size_t n) {
  if (n <= cap)
    return buf;
  return (WORD *)malloc(n * sizeof(WORD));
}

/* Runs the instructions of the execute buffer eb with the viewport vp. */
HRESULT d3d_exec_run(d3d_device *dev, d3d_exec *eb, d3d_viewport *vp) {
  const BYTE *base, *p, *end;
  d3d_viewport *saved = dev->cur;
  WORD local[384], *idx;
  HRESULT hr = D3D_OK;
  if (eb->locked)
    return D3DERR_EXECUTE_LOCKED;
  if (!vp->set)
    return D3DERR_VIEWPORTDATANOTSET;
  dev->cur = vp;
  base = eb->data + eb->ed.dwInstructionOffset;
  p = base;
  end = base + eb->ed.dwInstructionLength;
  while (p + sizeof(D3DINSTRUCTION) <= end && hr == D3D_OK) {
    D3DINSTRUCTION ins;
    const BYTE *d, *next;
    DWORD i, size;
    memcpy(&ins, p, sizeof(ins));
    d = p + sizeof(ins);
    size = (DWORD)ins.bSize * ins.wCount;
    if (size > (DWORD)(end - d)) {
      hr = D3DERR_EXECUTE_FAILED;
      break;
    }
    next = d + size;
    switch (ins.bOpcode) {
    case D3DOP_EXIT:
      next = end;
      break;
    case D3DOP_POINT:
      for (i = 0; i < ins.wCount && hr == D3D_OK; i++) {
        D3DPOINT pt;
        DWORD k;
        if (ins.bSize < sizeof(pt)) {
          hr = D3DERR_EXECUTE_FAILED;
          break;
        }
        memcpy(&pt, d + (size_t)i * ins.bSize, sizeof(pt));
        idx = index_buffer(local, 384, pt.wCount);
        if (!idx) {
          hr = E_OUTOFMEMORY;
          break;
        }
        for (k = 0; k < pt.wCount; k++)
          idx[k] = (WORD)(pt.wFirst + k);
        hr = draw_indexed(dev, D3DPT_POINTLIST, idx, pt.wCount);
        if (idx != local)
          free(idx);
      }
      break;
    case D3DOP_LINE:
    case D3DOP_TRIANGLE: {
      int tri = ins.bOpcode == D3DOP_TRIANGLE;
      size_t per = tri ? 3 : 2;
      if (ins.bSize < (tri ? sizeof(D3DTRIANGLE) : sizeof(D3DLINE))) {
        hr = D3DERR_EXECUTE_FAILED;
        break;
      }
      idx = index_buffer(local, 384, per * ins.wCount);
      if (!idx) {
        hr = E_OUTOFMEMORY;
        break;
      }
      for (i = 0; i < ins.wCount; i++) {
        WORD w[3];
        memcpy(w, d + (size_t)i * ins.bSize, per * sizeof(WORD));
        memcpy(idx + i * per, w, per * sizeof(WORD));
      }
      hr = draw_indexed(dev, tri ? D3DPT_TRIANGLELIST : D3DPT_LINELIST, idx, per * ins.wCount);
      if (idx != local)
        free(idx);
      break;
    }
    case D3DOP_SPAN:
      /* Each span is a row of points. */
      for (i = 0; i < ins.wCount && hr == D3D_OK; i++) {
        D3DSPAN sp;
        DWORD k;
        if (ins.bSize < sizeof(sp)) {
          hr = D3DERR_EXECUTE_FAILED;
          break;
        }
        memcpy(&sp, d + (size_t)i * ins.bSize, sizeof(sp));
        idx = index_buffer(local, 384, sp.wCount);
        if (!idx) {
          hr = E_OUTOFMEMORY;
          break;
        }
        for (k = 0; k < sp.wCount; k++)
          idx[k] = (WORD)(sp.wFirst + k);
        hr = draw_indexed(dev, D3DPT_POINTLIST, idx, sp.wCount);
        if (idx != local)
          free(idx);
      }
      break;
    case D3DOP_MATRIXLOAD:
      for (i = 0; i < ins.wCount; i++) {
        D3DMATRIXLOAD ml;
        D3DMATRIX *dst, *src;
        if (ins.bSize < sizeof(ml))
          break;
        memcpy(&ml, d + (size_t)i * ins.bSize, sizeof(ml));
        dst = d3d_device_matrix(dev, ml.hDestMatrix);
        src = d3d_device_matrix(dev, ml.hSrcMatrix);
        if (dst && src) {
          *dst = *src;
          d3d_device_matrix_changed(dev, ml.hDestMatrix);
        }
      }
      break;
    case D3DOP_MATRIXMULTIPLY:
      for (i = 0; i < ins.wCount; i++) {
        D3DMATRIXMULTIPLY mm;
        D3DMATRIX *dst, *a, *b;
        if (ins.bSize < sizeof(mm))
          break;
        memcpy(&mm, d + (size_t)i * ins.bSize, sizeof(mm));
        dst = d3d_device_matrix(dev, mm.hDestMatrix);
        a = d3d_device_matrix(dev, mm.hSrcMatrix1);
        b = d3d_device_matrix(dev, mm.hSrcMatrix2);
        if (dst && a && b) {
          d3d_mat_mul(dst, a, b);
          d3d_device_matrix_changed(dev, mm.hDestMatrix);
        }
      }
      break;
    case D3DOP_STATETRANSFORM:
    case D3DOP_STATELIGHT:
    case D3DOP_STATERENDER:
      for (i = 0; i < ins.wCount; i++) {
        DWORD st[2];
        if (ins.bSize < sizeof(st))
          break;
        memcpy(st, d + (size_t)i * ins.bSize, sizeof(st));
        if (ins.bOpcode == D3DOP_STATERENDER) {
          d3d_device_set_rs(dev, st[0], st[1]);
        } else if (ins.bOpcode == D3DOP_STATELIGHT) {
          if (st[0] >= 1 && st[0] < D3D_NUM_LS)
            dev->ls[st[0]] = st[1];
        } else if (st[0] >= D3DTRANSFORMSTATE_WORLD && st[0] <= D3DTRANSFORMSTATE_PROJECTION) {
          dev->xform_handle[st[0]] = st[1];
          d3d_device_matrix_changed(dev, st[1]);
        }
      }
      break;
    case D3DOP_PROCESSVERTICES:
      for (i = 0; i < ins.wCount && hr == D3D_OK; i++) {
        D3DPROCESSVERTICES pv;
        if (ins.bSize < sizeof(pv)) {
          hr = D3DERR_EXECUTE_FAILED;
          break;
        }
        memcpy(&pv, d + (size_t)i * ins.bSize, sizeof(pv));
        hr = op_process(dev, eb, vp, &pv);
      }
      break;
    case D3DOP_TEXTURELOAD:
      for (i = 0; i < ins.wCount; i++) {
        D3DTEXTURELOAD tl;
        d3d_texture *dst, *src;
        if (ins.bSize < sizeof(tl))
          break;
        memcpy(&tl, d + (size_t)i * ins.bSize, sizeof(tl));
        dst = d3d_texture_get(tl.hDestTexture);
        src = d3d_texture_get(tl.hSrcTexture);
        if (dst && src)
          d3d_texture_load(dst, src);
      }
      break;
    case D3DOP_BRANCHFORWARD:
      for (i = 0; i < ins.wCount; i++) {
        D3DBRANCH br;
        int take;
        if (ins.bSize < sizeof(br))
          break;
        memcpy(&br, d + (size_t)i * ins.bSize, sizeof(br));
        take = (eb->ed.dsStatus.dwStatus & br.dwMask) == br.dwValue;
        if (br.bNegate)
          take = !take;
        if (take) {
          /* The offset is from the start of this instruction. */
          if (!br.dwOffset || br.dwOffset >= (DWORD)(end - p))
            next = end;
          else
            next = p + br.dwOffset;
          break;
        }
      }
      break;
    case D3DOP_SETSTATUS:
      for (i = 0; i < ins.wCount; i++) {
        D3DSTATUS st;
        if (ins.bSize < sizeof(st))
          break;
        memcpy(&st, d + (size_t)i * ins.bSize, sizeof(st));
        if (st.dwFlags & D3DSETSTATUS_STATUS)
          eb->ed.dsStatus.dwStatus = st.dwStatus;
        if (st.dwFlags & D3DSETSTATUS_EXTENTS)
          eb->ed.dsStatus.drExtent = st.drExtent;
      }
      break;
    default:
      hr = D3DERR_EXECUTE_FAILED;
      break;
    }
    p = next;
  }
  dev->cur = saved;
  return hr;
}
