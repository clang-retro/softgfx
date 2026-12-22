/* core.c - the device of the core of Direct3D 8 and 9.
 *
 * A device of Direct3D 8 or 9 has a hidden DirectDraw object and a
 * DirectX 7 device that draws. The swap chains, the render targets and
 * the depth stencil surfaces have DirectDraw surfaces. This file gives
 * the functions of d3dcore.h for the device: creation, presentation,
 * the states, the state blocks and the draws.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>
#include "core_int.h"

/* The layouts of D3DLIGHT8, D3DMATERIAL8 and D3DVIEWPORT8 are the
 * layouts of the DirectX 7 structures. Stop the build if they are not. */
typedef char core_check_light[sizeof(D3DLIGHT7) == 104 ? 1 : -1];
typedef char core_check_material[sizeof(D3DMATERIAL7) == 68 ? 1 : -1];
typedef char core_check_viewport[sizeof(D3DVIEWPORT7) == 24 ? 1 : -1];

/* Gives the error of Direct3D 8 and 9 for the error hr of DirectX 7. */
static HRESULT xerr(HRESULT hr) {
  if (SUCCEEDED(hr))
    return D3D_OK;
  if (hr == E_OUTOFMEMORY || hr == DDERR_OUTOFMEMORY)
    return E_OUTOFMEMORY;
  return D3DC_INVALIDCALL;
}

/* ---- Creation ---- */

/* Gives the size of the back buffers of pp: the size in pp, or the size
 * of the client area of the window. */
static void back_size(const d3dc_present *pp, HWND hwnd, UINT *w, UINT *h) {
  int cw = 0, ch = 0;
  *w = pp->width;
  *h = pp->height;
  if ((!*w || !*h) && hwnd)
    sgfx_plat_client_size((sgfx_hwnd)hwnd, &cw, &ch);
  if (!*w)
    *w = cw > 0 ? (UINT)cw : 640;
  if (!*h)
    *h = ch > 0 ? (UINT)ch : 480;
}

/* Makes the back buffer of the swap chain s for its parameters. */
static HRESULT swap_buffers(d3dc_device *d, d3dc_swap *s) {
  UINT w, h;
  HRESULT hr;
  HWND hwnd = s->pp.hwnd ? s->pp.hwnd : d->focus;
  if (!d3dc_format_ok(s->pp.format, D3DC_USE_BACKBUFFER))
    return D3DC_INVALIDCALL;
  back_size(&s->pp, hwnd, &w, &h);
  s->pp.width = w;
  s->pp.height = h;
  if (!s->pp.count)
    s->pp.count = 1;
  hr = core_surf_dds(d, w, h, s->pp.format, D3DC_USAGE_RENDERTARGET, 1, &s->back);
  if (FAILED(hr))
    return hr;
  s->back->container = s;
  s->back->implicit = D3DC_IMPLICIT_SWAP;
  s->back->lockable = (s->pp.flags & 1) != 0; /* D3DPRESENTFLAG_LOCKABLE_BACKBUFFER */
  if (!s->pp.windowed && hwnd)
    sgfx_plat_set_mode((sgfx_hwnd)hwnd, (int)w, (int)h, d3dc_format_bits(s->pp.format));
  return D3D_OK;
}

/* Makes the automatic depth stencil surface of the size of the render
 * target and makes it the depth stencil surface. */
static HRESULT make_auto_ds(d3dc_device *d, const d3dc_present *pp) {
  HRESULT hr = core_surf_dds(d, d->rt->width, d->rt->height, pp->ds_format,
                             D3DC_USAGE_DEPTHSTENCIL, 1, &d->auto_ds);
  if (FAILED(hr))
    return hr;
  d->auto_ds->implicit = D3DC_IMPLICIT_DEVICE;
  d->ds = d->auto_ds;
  return D3D_OK;
}

/* Frees the back buffer of the swap chain s. */
static void swap_free(d3dc_swap *s) {
  if (s->back) {
    core_surf_destroy(s->back);
    s->back = NULL;
  }
}

/* Connects the depth stencil surface ds (NULL for none) to the render
 * target rt: the DirectX 7 device tests the depth when the render
 * target has a Z-buffer. */
static void attach_ds(d3dc_surf *rt, d3dc_surf *ds) {
  dd_surface *r = CORE_DDS(rt), *z = ds ? CORE_DDS(ds) : NULL;
  if (r->zbuffer == z)
    return;
  if (z)
    z->iface3.lpVtbl->AddRef(&z->iface3);
  if (r->zbuffer)
    r->zbuffer->iface3.lpVtbl->Release(&r->zbuffer->iface3);
  r->zbuffer = z;
}

/* Makes the viewport the full render target. */
static void full_viewport(d3dc_device *d) {
  D3DVIEWPORT7 vp;
  memset(&vp, 0, sizeof(vp));
  vp.dwWidth = d->rt->width;
  vp.dwHeight = d->rt->height;
  vp.dvMaxZ = 1.0f;
  d->dev->vp7 = vp;
  /* Direct3D 9: the scissor rectangle is the full render target too. */
  d->dev->scissor[0] = d->dev->scissor[1] = 0;
  d->dev->scissor[2] = (long)d->rt->width;
  d->dev->scissor[3] = (long)d->rt->height;
}

/* Sets the states of Direct3D 8 and 9 that differ from the defaults of
 * the DirectX 7 device. */
static void default_states(d3dc_device *d) {
  d3d_device *dev = d->dev;
  int i;
  dev->rs[D3DRENDERSTATE_ZENABLE] = d->ds ? TRUE : FALSE;
  dev->rs[D3DRENDERSTATE_SPECULARENABLE] = FALSE;
  dev->rs[D3DRENDERSTATE_DITHERENABLE] = FALSE;
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    DWORD *t = dev->tss[i];
    t[SGFX_TSS_ADDRESSW] = D3DTADDRESS_WRAP;
    t[SGFX_TSS_COLORARG0] = t[SGFX_TSS_ALPHAARG0] = t[SGFX_TSS_RESULTARG] = D3DTA_CURRENT;
    t[D3DTSS_MAXANISOTROPY] = 1;
  }
  full_viewport(d);
}

/* Makes a device for the focus window. */
HRESULT d3dc_device_create(void *iface, void (*on_free)(void *iface), const d3dc_vtbls *vt,
                           HWND focus, const d3dc_present *pp, d3dc_device **out) {
  d3dc_device *d;
  LPDIRECTDRAW dd1 = NULL;
  void *p = NULL;
  HRESULT hr;
  if (!out || !pp || !vt)
    return D3DC_INVALIDCALL;
  *out = NULL;
  d = (d3dc_device *)calloc(1, sizeof(*d));
  if (!d)
    return E_OUTOFMEMORY;
  d->ref = 1;
  d->iface = iface;
  d->on_free = on_free;
  d->vt = *vt;
  d->focus = focus;
  d->swap.lpVtbl = vt->swap_chain;
  d->swap.dev = d;
  d->swap.implicit = 1;
  d->swap.pp = *pp;
  hr = DirectDrawCreate(NULL, &dd1, NULL);
  if (FAILED(hr))
    goto fail;
  d->dd = (dd_object *)(void *)dd1;
  hr = d3d_create(d->dd, 7, &p);
  if (FAILED(hr))
    goto fail;
  d->d3d7 = (IDirect3D7 *)p;
  hr = swap_buffers(d, &d->swap);
  if (FAILED(hr))
    goto fail;
  hr = d->d3d7->lpVtbl->CreateDevice(d->d3d7, &IID_IDirect3DTnLHalDevice,
                                     &CORE_DDS(d->swap.back)->iface7, &d->dev7);
  if (FAILED(hr))
    goto fail;
  d->dev = d3d_device_from7(d->dev7);
  d->rt = d->swap.back;
  if (pp->auto_ds) {
    hr = make_auto_ds(d, pp);
    if (FAILED(hr))
      goto fail;
    attach_ds(d->rt, d->ds);
  }
  default_states(d);
  memset(d->gamma, 0, sizeof(d->gamma));
  {
    int i;
    for (i = 0; i < 256; i++)
      d->gamma[i] = d->gamma[256 + i] = d->gamma[512 + i] = (WORD)(i * 257);
  }
  *out = d;
  return D3D_OK;
fail:
  d->on_free = NULL;
  d3dc_device_release(d);
  return xerr(hr) == E_OUTOFMEMORY ? E_OUTOFMEMORY : hr;
}

/* Adds a reference. */
ULONG d3dc_device_addref(d3dc_device *d) {
  return ++d->ref;
}

/* Removes a reference. After the last one, frees the device and the
 * interface object of the version. */
ULONG d3dc_device_release(d3dc_device *d) {
  ULONG r = --d->ref;
  if (r)
    return r;
  /* The surfaces and textures keep a reference: none is left, but the
   * device keeps its own targets and states. Give them back first. */
  d->ref = 1;
  if (d->dev) {
    int i;
    for (i = 0; i < D3D_NUM_STAGES; i++)
      d3d_device_set_xtex(d->dev, (DWORD)i, NULL);
    d3d_sblock_free_all(d->dev);
    for (i = 1; i <= D3D_EXTRA_RTS; i++)
      d3dc_set_render_target(d, (DWORD)i, NULL);
  }
  if (d->rt) {
    attach_ds(d->rt, NULL);
    core_hold(d->rt, 0);
  }
  core_hold(d->ds, 0);
  core_surf_destroy(d->auto_ds);
  if (d->dev7)
    d->dev7->lpVtbl->Release(d->dev7);
  swap_free(&d->swap);
  if (d->d3d7)
    d->d3d7->lpVtbl->Release(d->d3d7);
  if (d->dd)
    d->dd->iface1.lpVtbl->Release(&d->dd->iface1);
  free(d->pals);
  if (d->on_free)
    d->on_free(d->iface);
  free(d);
  return 0;
}

/* Gives the interface object of the version. */
void *d3dc_device_iface(d3dc_device *d) {
  return d->iface;
}

/* Sets the functions of the state of the version in the state blocks. */
void d3dc_device_sb_ext(d3dc_device *d, const d3dc_sb_ext *ext, void *user) {
  d->dev->sb_ext = ext;
  d->dev->sb_user = user;
}

/* Gives the implicit swap chain. */
d3dc_swap *d3dc_device_swap(d3dc_device *d) {
  return &d->swap;
}

/* Changes the presentation parameters. */
HRESULT d3dc_device_reset(d3dc_device *d, const d3dc_present *pp) {
  d3dc_swap old = d->swap;
  HRESULT hr;
  int i;
  d->swap.back = NULL;
  d->swap.pp = *pp;
  hr = swap_buffers(d, &d->swap);
  if (FAILED(hr)) {
    d->swap = old;
    return hr;
  }
  for (i = 0; i < D3D_NUM_STAGES; i++)
    d3d_device_set_xtex(d->dev, (DWORD)i, NULL);
  d3d_sblock_free_all(d->dev);
  for (i = 1; i <= D3D_EXTRA_RTS; i++)
    d3dc_set_render_target(d, (DWORD)i, NULL);
  hr = d3dc_set_targets(d, d->swap.back, NULL);
  swap_free(&old);
  core_surf_destroy(d->auto_ds);
  d->auto_ds = NULL;
  if (SUCCEEDED(hr) && pp->auto_ds) {
    hr = make_auto_ds(d, pp);
    if (SUCCEEDED(hr))
      hr = d3dc_set_targets(d, d->rt, d->auto_ds);
  }
  /* The states go back to the defaults of a new device. */
  d->dev->dirty = 0;
  memset(d->dev->tss, 0, sizeof(d->dev->tss));
  {
    LPDIRECTDRAWSURFACE7 s7 = &CORE_DDS(d->rt)->iface7;
    IDirect3DDevice7 *n = NULL;
    if (SUCCEEDED(d->d3d7->lpVtbl->CreateDevice(d->d3d7, &IID_IDirect3DTnLHalDevice, s7, &n))) {
      const d3d_sb_ext *ext = d->dev->sb_ext;
      void *user = d->dev->sb_user;
      d->dev7->lpVtbl->Release(d->dev7);
      d->dev7 = n;
      d->dev = d3d_device_from7(n);
      d->dev->sb_ext = ext;
      d->dev->sb_user = user;
    }
  }
  default_states(d);
  return hr;
}

/* ---- Swap chains ---- */

/* Makes an additional swap chain. */
HRESULT d3dc_swap_create(d3dc_device *d, const d3dc_present *pp, d3dc_swap **out) {
  d3dc_swap *s;
  HRESULT hr;
  if (!out || !pp)
    return D3DC_INVALIDCALL;
  s = (d3dc_swap *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = d->vt.swap_chain;
  s->ref = 1;
  s->dev = d;
  s->pp = *pp;
  hr = swap_buffers(d, s);
  if (FAILED(hr)) {
    free(s);
    return hr;
  }
  d3dc_device_addref(d);
  *out = s;
  return D3D_OK;
}

/* Adds a reference. The implicit swap chain has the references of its
 * device. */
ULONG d3dc_swap_addref(d3dc_swap *s) {
  if (s->implicit)
    return d3dc_device_addref(s->dev);
  return ++s->ref;
}

/* Removes a reference and frees an additional swap chain after the last
 * one. */
ULONG d3dc_swap_release(d3dc_swap *s) {
  d3dc_device *d = s->dev;
  if (s->implicit)
    return d3dc_device_release(d);
  if (--s->ref)
    return s->ref;
  swap_free(s);
  free(s);
  d3dc_device_release(d);
  return 0;
}

/* Fills r from the RECT rc, or with the full w x h area when rc is
 * NULL. Gives 0 when the rectangle is empty. */
static int irect(sgfx_irect *r, const RECT *rc, int w, int h) {
  if (rc) {
    r->x = rc->left;
    r->y = rc->top;
    r->w = rc->right - rc->left;
    r->h = rc->bottom - rc->top;
  } else {
    r->x = 0;
    r->y = 0;
    r->w = w;
    r->h = h;
  }
  return r->w > 0 && r->h > 0;
}

/* Shows the back buffer of the swap chain s. */
HRESULT d3dc_swap_present(d3dc_swap *s, const RECT *src, const RECT *dst, HWND hwnd) {
  d3dc_device *d = s->dev;
  dd_surface *b = CORE_DDS(s->back);
  sgfx_irect sr, dr;
  int cw = 0, ch = 0;
  if (!hwnd)
    hwnd = s->pp.hwnd ? s->pp.hwnd : d->focus;
  DD_SYNC(b);
  if (!hwnd)
    return D3D_OK;
  sgfx_plat_client_size((sgfx_hwnd)hwnd, &cw, &ch);
  if (!s->pp.windowed) {
    cw = (int)s->pp.width;
    ch = (int)s->pp.height;
  }
  if (!irect(&sr, src, b->bits.width, b->bits.height) || !irect(&dr, dst, cw, ch))
    return D3D_OK;
  sgfx_plat_present((sgfx_hwnd)hwnd, &b->bits, &sr, &dr);
  return D3D_OK;
}

/* Copies the last frame (the back buffer of the implicit swap chain) to
 * dst. */
HRESULT d3dc_front_buffer(d3dc_device *d, d3dc_surf *dst) {
  sgfx_irect sr, dr;
  d3dc_surf *b = d->swap.back;
  if (!dst || dst->format != 21) /* D3DFMT_A8R8G8B8 */
    return D3DC_INVALIDCALL;
  irect(&sr, NULL, (int)b->width, (int)b->height);
  irect(&dr, NULL, (int)(dst->width < b->width ? dst->width : b->width),
        (int)(dst->height < b->height ? dst->height : b->height));
  sr.w = dr.w;
  sr.h = dr.h;
  return core_blit(b, &sr, dst, &dr, 0);
}

/* ---- Targets and scenes ---- */

/* Sets the render target and the depth stencil surface. */
HRESULT d3dc_set_targets(d3dc_device *d, d3dc_surf *rt, d3dc_surf *ds) {
  HRESULT hr;
  if (!rt || !rt->dds || !(rt->usage & D3DC_USAGE_RENDERTARGET))
    return D3DC_INVALIDCALL;
  if (ds && (!ds->dds || !(ds->usage & D3DC_USAGE_DEPTHSTENCIL) || ds->width < rt->width ||
             ds->height < rt->height))
    return D3DC_INVALIDCALL;
  if (rt != d->rt) {
    hr = d->dev7->lpVtbl->SetRenderTarget(d->dev7, &CORE_DDS(rt)->iface7, 0);
    if (FAILED(hr))
      return xerr(hr);
    attach_ds(d->rt, NULL);
    core_hold(rt, 1);
    core_hold(d->rt, 0);
    d->rt = rt;
  }
  if (ds != d->ds) {
    core_hold(ds, 1);
    core_hold(d->ds, 0);
    d->ds = ds;
  }
  attach_ds(d->rt, d->ds);
  full_viewport(d);
  return D3D_OK;
}

/* Sets the render target i (1 to 3) to rt, or removes it (NULL). rt has
 * the size of render target 0 when a draw uses it. */
HRESULT d3dc_set_render_target(d3dc_device *d, DWORD i, d3dc_surf *rt) {
  if (i < 1 || i > D3D_EXTRA_RTS ||
      (rt && (!rt->dds || !(rt->usage & D3DC_USAGE_RENDERTARGET))))
    return D3DC_INVALIDCALL;
  if (rt == d->mrt[i - 1])
    return D3D_OK;
  d3d_device_set_extra_rt(d->dev, (int)i - 1, rt ? CORE_DDS(rt) : NULL);
  core_hold(rt, 1);
  core_hold(d->mrt[i - 1], 0);
  d->mrt[i - 1] = rt;
  return D3D_OK;
}

/* Gives the render target i (0 to 3, no reference), or NULL. */
d3dc_surf *d3dc_get_render_target(d3dc_device *d, DWORD i) {
  if (i == 0)
    return d->rt;
  return i <= D3D_EXTRA_RTS ? d->mrt[i - 1] : NULL;
}

/* Gives the render target (no reference). */
d3dc_surf *d3dc_render_target(d3dc_device *d) {
  return d->rt;
}

/* Gives the depth stencil surface (no reference), or NULL. */
d3dc_surf *d3dc_depth_stencil(d3dc_device *d) {
  return d->ds;
}

/* Starts a scene. */
HRESULT d3dc_begin_scene(d3dc_device *d) {
  if (d->in_scene)
    return D3DC_INVALIDCALL;
  d->in_scene = 1;
  return D3D_OK;
}

/* Ends a scene: the pixels go to the render target. */
HRESULT d3dc_end_scene(d3dc_device *d) {
  if (!d->in_scene)
    return D3DC_INVALIDCALL;
  d->in_scene = 0;
  d3d_device_flush(d->dev, 0);
  return D3D_OK;
}

/* Clears rectangles of the viewport. */
HRESULT d3dc_clear(d3dc_device *d, DWORD count, const void *rects, DWORD flags, DWORD color,
                   float z, DWORD stencil) {
  if ((flags & (D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL)) && !d->ds)
    return D3DC_INVALIDCALL;
  if (!rects)
    count = 0;
  return xerr(d->dev7->lpVtbl->Clear(d->dev7, count, (LPD3DRECT)rects, flags, color, z, stencil));
}

/* ---- States ---- */

/* Changes a render state. */
HRESULT d3dc_set_rs(d3dc_device *d, DWORD t, DWORD v) {
  return xerr(d3d_device_set_rs_rec(d->dev, t, v));
}

/* Gives a render state. */
HRESULT d3dc_get_rs(d3dc_device *d, DWORD t, DWORD *v) {
  if (!v || t < 1 || t >= D3D_NUM_RS)
    return D3DC_INVALIDCALL;
  *v = d->dev->rs[t];
  return D3D_OK;
}

/* Changes a texture stage state. MIPFILTER of Direct3D 8 and 9 (none 0,
 * point 1, linear 2) is one less than D3DTFP of DirectX 7. */
/* Gives the value of the core for the value v of the texture stage
 * state t of Direct3D 8 and 9. */
static DWORD tss_value(DWORD t, DWORD v) {
  if (t == D3DTSS_MIPFILTER)
    v = v > 2 ? D3DTFP_LINEAR : v + 1;
  return v;
}

HRESULT d3dc_set_tss(d3dc_device *d, DWORD stage, DWORD t, DWORD v) {
  return xerr(d3d_device_set_tss_rec(d->dev, stage, t, tss_value(t, v)));
}

/* For the next draw only: unit u reads the texture t with the states of
 * unit u, changed by the n states types[i] = values[i]. */
void d3dc_set_unit_texture(d3dc_device *d, DWORD u, d3dc_res *t, const BYTE *types,
                           const DWORD *values, UINT n) {
  d3d_device *dev = d->dev;
  UINT i;
  if (u >= D3D_GL_STAGES)
    return;
  memcpy(dev->unit_tss[u], dev->tss[u], sizeof(dev->unit_tss[u]));
  for (i = 0; i < n; i++)
    if (types[i] && types[i] < D3D_NUM_TSS)
      dev->unit_tss[u][types[i]] = tss_value(types[i], values[i]);
  dev->unit_x[u] = t;
  dev->unit_over |= 1u << u;
}

/* Sets the scissor rectangle. */
HRESULT d3dc_set_scissor(d3dc_device *d, const RECT *r) {
  if (!r || r->left > r->right || r->top > r->bottom)
    return D3DC_INVALIDCALL;
  d->dev->scissor[0] = r->left;
  d->dev->scissor[1] = r->top;
  d->dev->scissor[2] = r->right;
  d->dev->scissor[3] = r->bottom;
  return D3D_OK;
}

/* Gives the scissor rectangle. */
HRESULT d3dc_get_scissor(d3dc_device *d, RECT *r) {
  if (!r)
    return D3DC_INVALIDCALL;
  r->left = d->dev->scissor[0];
  r->top = d->dev->scissor[1];
  r->right = d->dev->scissor[2];
  r->bottom = d->dev->scissor[3];
  return D3D_OK;
}

/* ---- Occlusion queries ---- */

/* Makes a query of softgl. Gives 0 on failure. */
unsigned d3dc_query_create(d3dc_device *d) {
  GLuint q = 0;
  if (!d3d_device_prepare(d->dev))
    return 0;
  glGenQueries(1, &q);
  return q;
}

/* Frees a query. */
void d3dc_query_free(d3dc_device *d, unsigned q) {
  GLuint id = q;
  if (q && d3d_device_prepare(d->dev))
    glDeleteQueries(1, &id);
}

/* Starts (begin 1) or stops (begin 0) the count of the samples that
 * the draws write. */
HRESULT d3dc_query_mark(d3dc_device *d, unsigned q, int begin) {
  if (!q || !d3d_device_prepare(d->dev))
    return D3DC_INVALIDCALL;
  if (begin)
    glBeginQuery(GL_SAMPLES_PASSED, q);
  else
    glEndQuery(GL_SAMPLES_PASSED);
  return D3D_OK;
}

/* Gives the number of samples of a stopped query. */
HRESULT d3dc_query_result(d3dc_device *d, unsigned q, DWORD *samples) {
  GLuint n = 0;
  if (!q || !samples || !d3d_device_prepare(d->dev))
    return D3DC_INVALIDCALL;
  glGetQueryObjectuiv(q, GL_QUERY_RESULT, &n);
  *samples = n;
  return D3D_OK;
}

/* Gives a texture stage state. */
HRESULT d3dc_get_tss(d3dc_device *d, DWORD stage, DWORD t, DWORD *v) {
  if (!v || stage >= D3D_NUM_STAGES || t < 1 || t >= D3D_NUM_TSS)
    return D3DC_INVALIDCALL;
  *v = d->dev->tss[stage][t];
  if (t == D3DTSS_MIPFILTER)
    *v = *v ? *v - 1 : 0;
  return D3D_OK;
}

/* Gives the DirectX 7 transform state of a transform state of Direct3D
 * 8 and 9, or 0. WORLD is 256 and WORLD1 to WORLD3 are 257 to 259. */
static DWORD xf7(DWORD t) {
  if (t == 256)
    return D3DTRANSFORMSTATE_WORLD;
  if (t >= 257 && t <= 259)
    return t - 257 + D3DTRANSFORMSTATE_WORLD1;
  if (t == D3DTRANSFORMSTATE_VIEW || t == D3DTRANSFORMSTATE_PROJECTION ||
      (t >= D3DTRANSFORMSTATE_TEXTURE0 && t <= D3DTRANSFORMSTATE_TEXTURE7))
    return t;
  return 0;
}

/* Changes a transform. Softgfx keeps only WORLD to WORLD3 of the world
 * matrices: the others have no effect. */
HRESULT d3dc_set_transform(d3dc_device *d, DWORD t, const float *m) {
  DWORD t7 = xf7(t);
  if (!m)
    return D3DC_INVALIDCALL;
  if (!t7)
    return t > 259 && t < 512 ? D3D_OK : D3DC_INVALIDCALL;
  return xerr(d->dev7->lpVtbl->SetTransform(d->dev7, (D3DTRANSFORMSTATETYPE)t7, (LPD3DMATRIX)m));
}

/* Gives a transform. */
HRESULT d3dc_get_transform(d3dc_device *d, DWORD t, float *m) {
  DWORD t7 = xf7(t);
  if (!m || !t7)
    return D3DC_INVALIDCALL;
  return xerr(d->dev7->lpVtbl->GetTransform(d->dev7, (D3DTRANSFORMSTATETYPE)t7, (LPD3DMATRIX)m));
}

/* Multiplies a transform by m (m on the right). */
HRESULT d3dc_multiply_transform(d3dc_device *d, DWORD t, const float *m) {
  D3DMATRIX a;
  HRESULT hr = d3dc_get_transform(d, t, &a._11);
  if (FAILED(hr) || !m)
    return D3DC_INVALIDCALL;
  d3d_mat_mul(&a, &a, (const D3DMATRIX *)m);
  return d3dc_set_transform(d, t, &a._11);
}

/* Changes the viewport. */
HRESULT d3dc_set_viewport(d3dc_device *d, const void *vp) {
  const D3DVIEWPORT7 *v = (const D3DVIEWPORT7 *)vp;
  if (!v || v->dwX + v->dwWidth > d->rt->width || v->dwY + v->dwHeight > d->rt->height)
    return D3DC_INVALIDCALL;
  return xerr(d->dev7->lpVtbl->SetViewport(d->dev7, (LPD3DVIEWPORT7)vp));
}

/* Gives the viewport. */
HRESULT d3dc_get_viewport(d3dc_device *d, void *vp) {
  return xerr(d->dev7->lpVtbl->GetViewport(d->dev7, (LPD3DVIEWPORT7)vp));
}

/* Changes the material. */
HRESULT d3dc_set_material(d3dc_device *d, const void *m) {
  return xerr(d->dev7->lpVtbl->SetMaterial(d->dev7, (LPD3DMATERIAL7)m));
}

/* Gives the material. */
HRESULT d3dc_get_material(d3dc_device *d, void *m) {
  return xerr(d->dev7->lpVtbl->GetMaterial(d->dev7, (LPD3DMATERIAL7)m));
}

/* Changes the light i. */
HRESULT d3dc_set_light(d3dc_device *d, DWORD i, const void *l) {
  return xerr(d->dev7->lpVtbl->SetLight(d->dev7, i, (LPD3DLIGHT7)l));
}

/* Gives the light i. */
HRESULT d3dc_get_light(d3dc_device *d, DWORD i, void *l) {
  return xerr(d->dev7->lpVtbl->GetLight(d->dev7, i, (LPD3DLIGHT7)l));
}

/* Turns the light i on or off. */
HRESULT d3dc_light_enable(d3dc_device *d, DWORD i, BOOL on) {
  return xerr(d->dev7->lpVtbl->LightEnable(d->dev7, i, on));
}

/* Tells if the light i is on. */
HRESULT d3dc_get_light_enable(d3dc_device *d, DWORD i, BOOL *on) {
  return xerr(d->dev7->lpVtbl->GetLightEnable(d->dev7, i, on));
}

/* Changes the user clip plane i. */
HRESULT d3dc_set_clip_plane(d3dc_device *d, DWORD i, const float *p) {
  return xerr(d->dev7->lpVtbl->SetClipPlane(d->dev7, i, (D3DVALUE *)p));
}

/* Gives the user clip plane i. */
HRESULT d3dc_get_clip_plane(d3dc_device *d, DWORD i, float *p) {
  return xerr(d->dev7->lpVtbl->GetClipPlane(d->dev7, i, p));
}

/* Changes the clip status. */
HRESULT d3dc_set_clip_status(d3dc_device *d, DWORD uni, DWORD inter) {
  d->clip_union = uni;
  d->clip_inter = inter;
  return D3D_OK;
}

/* Gives the clip status. */
HRESULT d3dc_get_clip_status(d3dc_device *d, DWORD *uni, DWORD *inter) {
  if (!uni || !inter)
    return D3DC_INVALIDCALL;
  *uni = d->clip_union;
  *inter = d->clip_inter;
  return D3D_OK;
}

/* Sets the texture of a stage. */
HRESULT d3dc_set_texture(d3dc_device *d, DWORD stage, d3dc_res *t) {
  if (t && t->kind != D3DC_TEXTURE && t->kind != D3DC_CUBETEXTURE &&
      t->kind != D3DC_VOLUMETEXTURE)
    return D3DC_INVALIDCALL;
  return xerr(d3d_device_set_xtex(d->dev, stage, t));
}

/* Gives the texture of a stage. */
d3dc_res *d3dc_get_texture(d3dc_device *d, DWORD stage) {
  return stage < D3D_NUM_STAGES ? d->dev->stage_x[stage] : NULL;
}

/* Tells if softgfx can draw with the texture stages in one pass. */
HRESULT d3dc_validate(d3dc_device *d, DWORD *passes) {
  HRESULT hr = d3d_device_validate(d->dev);
  if (passes)
    *passes = SUCCEEDED(hr) ? 1 : 0;
  if (hr == D3DERR_UNSUPPORTEDCOLOROPERATION || hr == D3DERR_UNSUPPORTEDALPHAOPERATION ||
      hr == D3DERR_UNSUPPORTEDCOLORARG || hr == D3DERR_UNSUPPORTEDALPHAARG ||
      hr == D3DERR_TOOMANYOPERATIONS)
    return hr; /* the codes of Direct3D 8 and 9 are the same */
  return xerr(hr);
}

/* ---- State blocks ---- */

/* Starts to record a state block. */
HRESULT d3dc_sb_begin(d3dc_device *d) {
  return xerr(d->dev7->lpVtbl->BeginStateBlock(d->dev7));
}

/* Stops the recording and gives the token of the block. */
HRESULT d3dc_sb_end(d3dc_device *d, DWORD *token) {
  return xerr(d->dev7->lpVtbl->EndStateBlock(d->dev7, token));
}

/* Sets the states of a block in the device. */
HRESULT d3dc_sb_apply(d3dc_device *d, DWORD token) {
  return xerr(d->dev7->lpVtbl->ApplyStateBlock(d->dev7, token));
}

/* Copies the values of the device to a block. */
HRESULT d3dc_sb_capture(d3dc_device *d, DWORD token) {
  return xerr(d->dev7->lpVtbl->CaptureStateBlock(d->dev7, token));
}

/* Deletes a block. */
HRESULT d3dc_sb_delete(d3dc_device *d, DWORD token) {
  return xerr(d->dev7->lpVtbl->DeleteStateBlock(d->dev7, token));
}

/* Makes a block with the states of the type (D3DSBT_). */
HRESULT d3dc_sb_create(d3dc_device *d, DWORD type, DWORD *token) {
  return xerr(d->dev7->lpVtbl->CreateStateBlock(d->dev7, (D3DSTATEBLOCKTYPE)type, token));
}

/* Gives 1 while the device records a block. */
int d3dc_sb_recording(d3dc_device *d) {
  return d->dev->rec != NULL;
}

/* ---- Palettes, gamma and the raster status ---- */

/* Changes the palette n. */
HRESULT d3dc_set_palette(d3dc_device *d, UINT n, const void *entries) {
  if (!entries || n > 0xFFFF)
    return D3DC_INVALIDCALL;
  if (n >= d->npals) {
    core_pal *p = (core_pal *)realloc(d->pals, (size_t)(n + 1) * sizeof(*p));
    if (!p)
      return E_OUTOFMEMORY;
    memset(p + d->npals, 0, (size_t)(n + 1 - d->npals) * sizeof(*p));
    d->pals = p;
    d->npals = n + 1;
  }
  memcpy(d->pals[n].e, entries, sizeof(d->pals[n].e));
  if (n == d->cur_pal)
    d->pal_serial++;
  return D3D_OK;
}

/* Gives the palette n. */
HRESULT d3dc_get_palette(d3dc_device *d, UINT n, void *entries) {
  if (!entries || n >= d->npals)
    return D3DC_INVALIDCALL;
  memcpy(entries, d->pals[n].e, sizeof(d->pals[n].e));
  return D3D_OK;
}

/* Selects the palette of the paletted textures. */
HRESULT d3dc_set_current_palette(d3dc_device *d, UINT n) {
  if (n >= d->npals)
    return D3DC_INVALIDCALL;
  if (n != d->cur_pal)
    d->pal_serial++;
  d->cur_pal = n;
  return D3D_OK;
}

/* Gives the palette of the paletted textures. */
HRESULT d3dc_get_current_palette(d3dc_device *d, UINT *n) {
  if (!n)
    return D3DC_INVALIDCALL;
  *n = d->cur_pal;
  return D3D_OK;
}

/* Keeps the gamma ramp. */
void d3dc_set_gamma(d3dc_device *d, const WORD *ramp) {
  if (ramp)
    memcpy(d->gamma, ramp, sizeof(d->gamma));
}

/* Gives the gamma ramp. */
void d3dc_get_gamma(d3dc_device *d, WORD *ramp) {
  if (ramp)
    memcpy(ramp, d->gamma, sizeof(d->gamma));
}

/* Gives the raster status from the time: 60 frames each second, with
 * h + h / 15 lines in each frame. */
void d3dc_raster_status(d3dc_device *d, BOOL *in_vblank, UINT *line) {
  UINT h = d->swap.pp.height ? d->swap.pp.height : 480, total = h + h / 15;
  unsigned long t = sgfx_plat_ticks() % 1000UL;
  unsigned long frame = (t * 60UL) % 1000UL; /* the part of the frame in 1/1000 */
  UINT l = (UINT)(frame * total / 1000UL);
  if (in_vblank)
    *in_vblank = l >= h;
  if (line)
    *line = l >= h ? 0 : l;
}

/* ---- Draws ---- */

/* Gives the number of vertices or indices of prims primitives. */
UINT d3dc_prim_verts(int pt, UINT prims) {
  switch (pt) {
  case D3DPT_POINTLIST:
    return prims;
  case D3DPT_LINELIST:
    return prims * 2;
  case D3DPT_LINESTRIP:
    return prims ? prims + 1 : 0;
  case D3DPT_TRIANGLELIST:
    return prims * 3;
  case D3DPT_TRIANGLESTRIP:
  case D3DPT_TRIANGLEFAN:
    return prims ? prims + 2 : 0;
  default:
    return 0;
  }
}

/* Fills e with the values of the vertex format fvf. data must not be
 * NULL. */
int d3dc_fvf_elems(DWORD fvf, const void *data, UINT stride, d3dc_elem *e) {
  d3d_vsrc s;
  int n = 0, i;
  if (!data || FAILED(d3d_vsrc_fvf(&s, fvf, data, 1)))
    return -1;
#define ELEM(p, t, u, ix)                                                                          \
  do {                                                                                             \
    e[n].data = (p);                                                                               \
    e[n].stride = stride;                                                                          \
    e[n].type = (t);                                                                               \
    e[n].usage = (u);                                                                              \
    e[n].index = (ix);                                                                             \
    n++;                                                                                           \
  } while (0)
  ELEM(s.pos, s.rhw ? D3DC_TYPE_FLOAT4 : 2, s.rhw ? D3DC_USAGE_POSITIONT : D3DC_USAGE_POSITION,
       0);
  if (s.nblend)
    ELEM(s.blend, s.nblend - 1, D3DC_USAGE_BLENDWEIGHT, 0);
  if (s.normal)
    ELEM(s.normal, 2, D3DC_USAGE_NORMAL, 0);
  if (s.diffuse)
    ELEM(s.diffuse, D3DC_TYPE_COLOR, D3DC_USAGE_COLOR, 0);
  if (s.specular)
    ELEM(s.specular, D3DC_TYPE_COLOR, D3DC_USAGE_COLOR, 1);
  for (i = 0; i < s.ntex; i++)
    ELEM(s.tex[i], s.tex_dim[i] - 1, D3DC_USAGE_TEXCOORD, i);
#undef ELEM
  return n;
}

/* Gives the size of a vertex of the format fvf, or 0. */
UINT d3dc_fvf_size(DWORD fvf) {
  return (UINT)d3d_fvf_size(fvf);
}

/* The texture coordinates of a set that the vertices do not have. */
static const float zero_tex[4] = {0.0f, 0.0f, 0.0f, 0.0f};

/* Fills src for n vertices with the values e. Gives D3DC_INVALIDCALL
 * for a value that the fixed function pipeline of softgfx cannot use. */
static HRESULT build_src(const d3dc_elem *e, int ne, UINT n, d3d_vsrc *src) {
  int i;
  memset(src, 0, sizeof(*src));
  src->count = n;
  for (i = 0; i < ne; i++) {
    const d3dc_elem *v = &e[i];
    int floats = v->type >= 0 && v->type <= D3DC_TYPE_FLOAT4;
    switch (v->usage) {
    case D3DC_USAGE_POSITION:
    case D3DC_USAGE_POSITIONT:
      if (v->index || !floats || v->type < 2)
        break;
      src->pos = v->data;
      src->pos_stride = v->stride;
      src->rhw = v->usage == D3DC_USAGE_POSITIONT;
      src->fvf |= src->rhw ? D3DFVF_XYZRHW : D3DFVF_XYZ;
      break;
    case D3DC_USAGE_BLENDWEIGHT:
      if (v->index || !floats)
        return D3DC_INVALIDCALL;
      src->blend = v->data;
      src->blend_stride = v->stride;
      src->nblend = v->type + 1;
      break;
    case D3DC_USAGE_NORMAL:
      if (v->index)
        break;
      if (v->type != 2)
        return D3DC_INVALIDCALL;
      src->normal = v->data;
      src->normal_stride = v->stride;
      src->fvf |= D3DFVF_NORMAL;
      break;
    case D3DC_USAGE_COLOR:
      if (v->type != D3DC_TYPE_COLOR || v->index > 1)
        return D3DC_INVALIDCALL;
      if (v->index) {
        src->specular = v->data;
        src->specular_stride = v->stride;
        src->fvf |= D3DFVF_SPECULAR;
      } else {
        src->diffuse = v->data;
        src->diffuse_stride = v->stride;
        src->fvf |= D3DFVF_DIFFUSE;
      }
      break;
    case D3DC_USAGE_TEXCOORD:
      if (!floats || v->index >= D3DDP_MAXTEXCOORD)
        return D3DC_INVALIDCALL;
      src->tex[v->index] = v->data;
      src->tex_stride[v->index] = v->stride;
      src->tex_dim[v->index] = v->type + 1;
      if (v->index >= src->ntex)
        src->ntex = v->index + 1;
      break;
    default: /* the point size and the blend indices: not used */
      break;
    }
  }
  if (!src->pos)
    return D3DC_INVALIDCALL;
  for (i = 0; i < src->ntex; i++) {
    if (!src->tex[i]) {
      src->tex[i] = (const BYTE *)zero_tex;
      src->tex_stride[i] = 0;
      src->tex_dim[i] = 2;
    }
  }
  src->fvf |= (DWORD)src->ntex << D3DFVF_TEXCOUNT_SHIFT;
  return D3D_OK;
}

/* Draws a primitive. */
HRESULT d3dc_draw(d3dc_device *d, int pt, const d3dc_elem *e, int ne, UINT nverts,
                  const void *idx, int isize, UINT nidx) {
  d3d_vsrc src;
  d3dc_elem in[D3DC_MAX_ELEMS];
  HRESULT hr;
  if (d->dev->vs) {
    /* The vertex shader reads the values of its input registers in
     * softgl attributes. */
    int i, n = 0;
    if (ne > D3DC_MAX_ELEMS)
      return D3DC_INVALIDCALL;
    for (i = 0; i < ne; i++) {
      int a = d3dc_shader_input(d->dev->vs, e[i].index);
      if (e[i].usage != D3DC_USAGE_REGISTER || e[i].type < 0 || e[i].type > 16)
        return D3DC_INVALIDCALL;
      if (a < 0)
        continue;
      in[n] = e[i];
      in[n++].index = a;
    }
    memset(&src, 0, sizeof(src));
    src.count = nverts;
    src.in = in;
    src.nin = n;
    hr = D3D_OK;
  } else {
    hr = build_src(e, ne, nverts, &src);
  }
  if (FAILED(hr))
    return hr;
  if (pt < D3DPT_POINTLIST || pt > D3DPT_TRIANGLEFAN)
    return D3DC_INVALIDCALL;
  return xerr(d3d_device_draw_ix(d->dev, (D3DPRIMITIVETYPE)pt, &src, idx, isize, nidx, 0));
}

/* Sets the shaders of the next draws and their constants. */
void d3dc_set_shaders(d3dc_device *d, d3dc_shader *vs, const float *vsc, UINT nvsc,
                      d3dc_shader *ps, const float *psc, UINT npsc) {
  d3d_device *dev = d->dev;
  dev->vs = vs;
  dev->ps = ps;
  dev->vsc = vsc;
  dev->nvsc = vsc ? nvsc : 0;
  dev->psc = psc;
  dev->npsc = psc ? npsc : 0;
  dev->vsi = dev->vsb = dev->psi = dev->psb = NULL;
  dev->unit_over = 0;
}

/* Sets the integer constants (4 for each register) and the boolean
 * constants of the shaders of the next draws (16 registers each), after
 * d3dc_set_shaders. NULL gives zeros. */
void d3dc_set_shader_ib(d3dc_device *d, const int *vsi, const int *vsb, const int *psi,
                        const int *psb) {
  d3d_device *dev = d->dev;
  dev->vsi = vsi;
  dev->vsb = vsb;
  dev->psi = psi;
  dev->psb = psb;
}

/* Transforms and lights vertices to a vertex buffer. */
HRESULT d3dc_process_vertices(d3dc_device *d, const d3dc_elem *e, int ne, UINT first,
                              UINT count, d3dc_res *dst, UINT dst_first, DWORD flags) {
  d3d_vsrc src;
  UINT stride;
  DWORD op = D3DVOP_TRANSFORM | D3DVOP_CLIP;
  HRESULT hr;
  if (!dst || dst->kind != D3DC_VERTEXBUFFER || !dst->fvf)
    return D3DC_INVALIDCALL;
  stride = d3dc_fvf_size(dst->fvf);
  if (!stride || (UINT64)(dst_first + count) * stride > dst->size)
    return D3DC_INVALIDCALL;
  hr = build_src(e, ne, first + count, &src);
  if (FAILED(hr))
    return hr;
  if (d->dev->rs[D3DRENDERSTATE_LIGHTING])
    op |= D3DVOP_LIGHT;
  return xerr(d3d_process_vertices(d->dev, &src, first, count, op, dst->data, dst->fvf, dst_first,
                                   flags & D3DPV_DONOTCOPYDATA));
}
