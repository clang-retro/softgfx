/* device8.c - IDirect3DDevice8.
 *
 * The device keeps the states of Direct3D 8 that the core does not have:
 * the vertex shader (an FVF code or a declaration), the vertex streams,
 * the indices and the shader constants. It sends the other methods to
 * the core. A draw makes the vertex values (d3dc_elem) from the streams
 * and the vertex shader.
 *
 * The programmable shaders (vs_1_1, ps_1_1 to ps_1_4) are shaders of
 * the core (shader.c), which changes them into ARB programs of softgl.
 * A draw gives the shaders and the constants to the core.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d3d8_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

#define DEV(p) ((d3d8_device *)(void *)(p))
#define CORE(p) (DEV(p)->core)

/* ---- The states of Direct3D 8 in the state blocks ---- */

/* The data of a state block: a copy of the states and the marks of the
 * states that the block keeps. */
typedef struct d3d8_sb {
  d3d8_state st;
  BYTE vs_on, ps_on, ib_on;
  BYTE stream_on[D3DC_STREAMS];
  BYTE vsc_on[D3D8_VS_CONSTS];
  BYTE psc_on[D3D8_PS_CONSTS];
} d3d8_sb;

/* Gives the state that the setters change: the block that the device
 * records, or the device. Sets *mark to the marks of the block, or to
 * NULL. */
static d3d8_state *target(d3d8_device *d, d3d8_sb **mark) {
  *mark = d3dc_sb_recording(d->core) ? d->rec : NULL;
  return *mark ? &(*mark)->st : &d->st;
}

/* Replaces the buffer reference *slot with b. */
static void set_ref(d3dc_res **slot, d3dc_res *b) {
  if (b)
    d3dc_res_addref(b);
  if (*slot)
    d3dc_res_release(*slot);
  *slot = b;
}

/* Copies the marked states of the block from src to dst. A NULL block
 * copies all the states. */
static void copy_state(d3d8_state *dst, const d3d8_state *src, const d3d8_sb *b) {
  int i;
  if (!b || b->vs_on)
    dst->vs = src->vs;
  if (!b || b->ps_on)
    dst->ps = src->ps;
  for (i = 0; i < D3DC_STREAMS; i++)
    if (!b || b->stream_on[i]) {
      set_ref(&dst->streams[i].vb, src->streams[i].vb);
      dst->streams[i].stride = src->streams[i].stride;
    }
  if (!b || b->ib_on) {
    set_ref(&dst->ib, src->ib);
    dst->base = src->base;
  }
  for (i = 0; i < D3D8_VS_CONSTS; i++)
    if (!b || b->vsc_on[i])
      memcpy(dst->vsc[i], src->vsc[i], sizeof(dst->vsc[i]));
  for (i = 0; i < D3D8_PS_CONSTS; i++)
    if (!b || b->psc_on[i])
      memcpy(dst->psc[i], src->psc[i], sizeof(dst->psc[i]));
}

/* Releases the buffer references of a state. */
static void free_state(d3d8_state *s) {
  int i;
  for (i = 0; i < D3DC_STREAMS; i++)
    set_ref(&s->streams[i].vb, NULL);
  set_ref(&s->ib, NULL);
}

/* Makes the data of a block of the type t (0: a recorded block). */
static void *sb_create(void *user, DWORD t) {
  d3d8_device *d = (d3d8_device *)user;
  d3d8_sb *b = (d3d8_sb *)calloc(1, sizeof(*b));
  int all = t == D3DSBT_ALL, pixel = all || t == D3DSBT_PIXELSTATE,
      vertex = all || t == D3DSBT_VERTEXSTATE;
  if (!b)
    return NULL;
  if (pixel) {
    b->ps_on = 1;
    memset(b->psc_on, 1, sizeof(b->psc_on));
  }
  if (vertex) {
    b->vs_on = 1;
    memset(b->vsc_on, 1, sizeof(b->vsc_on));
  }
  if (all) {
    b->ib_on = 1;
    memset(b->stream_on, 1, sizeof(b->stream_on));
  }
  if (!t)
    d->rec = b; /* BeginStateBlock: the setters change this block */
  return b;
}

/* Copies the states of the device to the block. */
static void sb_capture(void *user, void *data) {
  d3d8_sb *b = (d3d8_sb *)data;
  copy_state(&b->st, &((d3d8_device *)user)->st, b);
}

/* Sets the states of the block in the device. */
static void sb_apply(void *user, void *data) {
  d3d8_sb *b = (d3d8_sb *)data;
  copy_state(&((d3d8_device *)user)->st, &b->st, b);
}

/* Frees the data of a block. */
static void sb_destroy(void *user, void *data) {
  d3d8_device *d = (d3d8_device *)user;
  d3d8_sb *b = (d3d8_sb *)data;
  if (d->rec == b)
    d->rec = NULL;
  free_state(&b->st);
  free(b);
}

static const d3dc_sb_ext sb_ext = {sb_create, sb_capture, sb_apply, sb_destroy};

/* ---- Vertex shader declarations ---- */

/* Gives the bytes of a value of the type t (D3DVSDT_), or 0. */
static UINT type_size(int t) {
  static const BYTE sizes[] = {4, 8, 12, 16, 4, 4, 4, 8};
  return t >= 0 && t < 8 ? sizes[t] : 0;
}

/* Gives the number of tokens of a declaration with the end token, or 0
 * when the declaration is not correct. Fills the values (at most
 * D3DC_MAX_ELEMS) in e when e is not NULL. */
static UINT parse_decl(const DWORD *decl, d3d8_decl_elem *e, UINT *ne) {
  UINT i = 0, n = 0, stream = 0, off = 0;
  for (;; i++) {
    DWORD tok = decl[i];
    DWORD type = (tok & D3DVSD_TOKENTYPEMASK) >> D3DVSD_TOKENTYPESHIFT;
    if (tok == D3DVSD_END())
      break;
    switch (type) {
    case D3DVSD_TOKEN_NOP:
      break;
    case D3DVSD_TOKEN_STREAM:
      if (tok & D3DVSD_STREAMTESSMASK)
        return 0; /* softgfx has no tessellator */
      stream = tok & D3DVSD_STREAMNUMBERMASK;
      off = 0;
      break;
    case D3DVSD_TOKEN_STREAMDATA:
      if (tok & D3DVSD_DATALOADTYPEMASK) {
        off += 4 * ((tok & D3DVSD_SKIPCOUNTMASK) >> D3DVSD_SKIPCOUNTSHIFT);
      } else {
        int t = (int)((tok & D3DVSD_DATATYPEMASK) >> D3DVSD_DATATYPESHIFT);
        if (!type_size(t) || n >= D3DC_MAX_ELEMS)
          return 0;
        if (e) {
          e[n].stream = stream;
          e[n].offset = off;
          e[n].type = t;
          e[n].reg = (int)(tok & D3DVSD_VERTEXREGMASK);
        }
        n++;
        off += type_size(t);
      }
      break;
    case D3DVSD_TOKEN_CONSTMEM:
      i += 4 * ((tok & D3DVSD_CONSTCOUNTMASK) >> D3DVSD_CONSTCOUNTSHIFT);
      break;
    case D3DVSD_TOKEN_EXT:
      i += (tok & D3DVSD_EXTCOUNTMASK) >> D3DVSD_EXTCOUNTSHIFT;
      break;
    default:
      return 0;
    }
  }
  if (ne)
    *ne = n;
  return i + 1;
}

/* Sets the constants of the CONSTMEM tokens of a declaration in the
 * state st. */
static void decl_consts(const DWORD *decl, d3d8_state *st) {
  UINT i;
  for (i = 0; decl[i] != D3DVSD_END(); i++) {
    DWORD tok = decl[i];
    DWORD type = (tok & D3DVSD_TOKENTYPEMASK) >> D3DVSD_TOKENTYPESHIFT;
    if (type == D3DVSD_TOKEN_CONSTMEM) {
      UINT n = (tok & D3DVSD_CONSTCOUNTMASK) >> D3DVSD_CONSTCOUNTSHIFT;
      UINT a = tok & D3DVSD_CONSTADDRESSMASK;
      if (a + n <= D3D8_VS_CONSTS)
        memcpy(st->vsc[a], decl + i + 1, n * 4 * sizeof(float));
      i += 4 * n;
    } else if (type == D3DVSD_TOKEN_EXT) {
      i += (tok & D3DVSD_EXTCOUNTMASK) >> D3DVSD_EXTCOUNTSHIFT;
    }
  }
}

/* Changes an input register (D3DVSDE_) to a usage and a usage index of
 * the core. Gives 0 for a register that the fixed function does not
 * use. */
static int reg_usage(int reg, int *usage, int *index) {
  *index = 0;
  if (reg >= D3DVSDE_TEXCOORD0 && reg <= D3DVSDE_TEXCOORD7) {
    *usage = D3DC_USAGE_TEXCOORD;
    *index = reg - D3DVSDE_TEXCOORD0;
    return 1;
  }
  switch (reg) {
  case D3DVSDE_POSITION:
    *usage = D3DC_USAGE_POSITION;
    return 1;
  case D3DVSDE_BLENDWEIGHT:
    *usage = D3DC_USAGE_BLENDWEIGHT;
    return 1;
  case D3DVSDE_BLENDINDICES:
    *usage = D3DC_USAGE_BLENDINDICES;
    return 1;
  case D3DVSDE_NORMAL:
    *usage = D3DC_USAGE_NORMAL;
    return 1;
  case D3DVSDE_PSIZE:
    *usage = D3DC_USAGE_PSIZE;
    return 1;
  case D3DVSDE_DIFFUSE:
  case D3DVSDE_SPECULAR:
    *usage = D3DC_USAGE_COLOR;
    *index = reg - D3DVSDE_DIFFUSE;
    return 1;
  default:
    return 0;
  }
}

/* Gives the vertex shader of a handle, or NULL. */
static d3d8_vshader *vshader(d3d8_device *d, DWORD h) {
  UINT i = h >> 1;
  if (!(h & 1) || !i || i > d->nvshaders)
    return NULL;
  return d->vshaders[i - 1];
}

/* Gives the pixel shader of a handle, or NULL. */
static d3d8_pshader *pshader(d3d8_device *d, DWORD h) {
  return h && h <= d->npshaders ? d->pshaders[h - 1] : NULL;
}

/* Frees a vertex shader. */
static void free_vshader(d3d8_vshader *vs) {
  d3dc_shader_free(vs->sh);
  free(vs->decl);
  free(vs->elems);
  free(vs);
}

/* ---- Draws ---- */

/* Gives the address of vertex first of a stream, and checks that the
 * stream has count vertices from it. up is the data of DrawPrimitiveUP
 * for stream 0, or NULL. */
static const BYTE *stream_at(d3d8_device *d, UINT s, UINT first, UINT count, const void *up,
                             UINT up_stride, UINT *stride) {
  const d3d8_stream *st = &d->st.streams[s];
  if (up && s == 0) {
    *stride = up_stride;
    return (const BYTE *)up + (size_t)first * up_stride;
  }
  if (!st->vb || !st->stride)
    return NULL;
  if (((UINT64)first + count) * st->stride > st->vb->size)
    return NULL;
  *stride = st->stride;
  return st->vb->data + (size_t)first * st->stride;
}

/* Makes the vertex values of a draw of count vertices from vertex first
 * of the streams. Gives the number of values, or -1. */
static int make_elems(d3d8_device *d, UINT first, UINT count, const void *up, UINT up_stride,
                      d3dc_elem *e) {
  const BYTE *p;
  UINT stride, i;
  int n = 0;
  d3d8_vshader *vs;
  if (!(d->st.vs & 1)) {
    /* An FVF code: one stream. */
    p = stream_at(d, 0, first, count, up, up_stride, &stride);
    if (!p || !d->st.vs)
      return -1;
    return d3dc_fvf_elems(d->st.vs, p, stride, e);
  }
  vs = vshader(d, d->st.vs);
  if (!vs)
    return -1;
  for (i = 0; i < vs->nelems; i++) {
    const d3d8_decl_elem *v = &vs->elems[i];
    int usage = D3DC_USAGE_REGISTER, index = v->reg;
    /* A programmable shader reads the input registers. */
    if (!vs->sh && !reg_usage(v->reg, &usage, &index))
      continue;
    p = stream_at(d, v->stream, first, count, up, up_stride, &stride);
    if (!p)
      return -1;
    e[n].data = p + v->offset;
    e[n].stride = stride;
    e[n].type = v->type;
    e[n].usage = usage;
    e[n].index = index;
    n++;
  }
  return n;
}

/* Draws count vertices from vertex first, with nidx indices idx of isize
 * bytes, or without indices when idx is NULL. */
static HRESULT draw(d3d8_device *d, D3DPRIMITIVETYPE pt, UINT first, UINT count,
                    const void *idx, int isize, UINT nidx, const void *up, UINT up_stride) {
  d3dc_elem e[D3DC_MAX_ELEMS];
  int ne;
  if (!count)
    return D3DERR_INVALIDCALL;
  d3d8_vshader *vs = vshader(d, d->st.vs);
  d3d8_pshader *ps = pshader(d, d->st.ps);
  ne = make_elems(d, first, count, up, up_stride, e);
  if (ne < 0)
    return D3DERR_INVALIDCALL;
  d3dc_set_shaders(d->core, vs ? vs->sh : NULL, d->st.vsc[0], D3D8_VS_CONSTS,
                   ps ? ps->sh : NULL, d->st.psc[0], D3D8_PS_CONSTS);
  return d3dc_draw(d->core, (int)pt, e, ne, count, idx, isize, nidx);
}

/* Removes stream 0 and the indices after a draw with the data of the
 * program (DrawPrimitiveUP and DrawIndexedPrimitiveUP). */
static void up_done(d3d8_device *d) {
  set_ref(&d->st.streams[0].vb, NULL);
  d->st.streams[0].stride = 0;
  set_ref(&d->st.ib, NULL);
}

/* ---- IUnknown ---- */

static HRESULT STDMETHODCALLTYPE dev8_QueryInterface(IDirect3DDevice8 *This, REFIID riid,
                                                    void **ppv) {
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (!memcmp(riid, &iid_unknown, sizeof(GUID)) ||
      !memcmp(riid, &IID_IDirect3DDevice8, sizeof(GUID))) {
    d3dc_device_addref(CORE(This));
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE dev8_AddRef(IDirect3DDevice8 *This) {
  return d3dc_device_addref(CORE(This));
}

static ULONG STDMETHODCALLTYPE dev8_Release(IDirect3DDevice8 *This) {
  return d3dc_device_release(CORE(This));
}

/* Frees the device object after the last reference of the core device. */
static void dev8_free(void *iface) {
  d3d8_device *d = DEV(iface);
  UINT i;
  free_state(&d->st);
  for (i = 0; i < d->nvshaders; i++)
    if (d->vshaders[i])
      free_vshader(d->vshaders[i]);
  free(d->vshaders);
  for (i = 0; i < d->npshaders; i++)
    if (d->pshaders[i]) {
      d3dc_shader_free(d->pshaders[i]->sh);
      free(d->pshaders[i]);
    }
  free(d->pshaders);
  IDirect3D8_Release(d->d3d);
  free(d);
}

/* ---- The device and the display ---- */

static HRESULT STDMETHODCALLTYPE dev8_TestCooperativeLevel(IDirect3DDevice8 *This) {
  (void)This;
  return D3D_OK;
}

/* softgfx keeps the textures in system memory. */
static UINT STDMETHODCALLTYPE dev8_GetAvailableTextureMem(IDirect3DDevice8 *This) {
  (void)This;
  return 256u << 20;
}

static HRESULT STDMETHODCALLTYPE dev8_ResourceManagerDiscardBytes(IDirect3DDevice8 *This,
                                                                 DWORD bytes) {
  (void)This;
  (void)bytes;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetDirect3D(IDirect3DDevice8 *This, IDirect3D8 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  IDirect3D8_AddRef(DEV(This)->d3d);
  *out = DEV(This)->d3d;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetDeviceCaps(IDirect3DDevice8 *This, D3DCAPS8 *caps) {
  if (!caps)
    return D3DERR_INVALIDCALL;
  d3d8_caps(caps, DEV(This)->cp.DeviceType);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetDisplayMode(IDirect3DDevice8 *This, D3DDISPLAYMODE *m) {
  return IDirect3D8_GetAdapterDisplayMode(DEV(This)->d3d, 0, m);
}

static HRESULT STDMETHODCALLTYPE dev8_GetCreationParameters(IDirect3DDevice8 *This,
                                                           D3DDEVICE_CREATION_PARAMETERS *p) {
  if (!p)
    return D3DERR_INVALIDCALL;
  *p = DEV(This)->cp;
  return D3D_OK;
}

/* softgfx has no hardware cursor: the cursor methods keep the values
 * only. */
static HRESULT STDMETHODCALLTYPE dev8_SetCursorProperties(IDirect3DDevice8 *This, UINT x, UINT y,
                                                         IDirect3DSurface8 *bmp) {
  (void)This;
  (void)x;
  (void)y;
  return d3d8_surf(bmp) ? D3D_OK : D3DERR_INVALIDCALL;
}

static void STDMETHODCALLTYPE dev8_SetCursorPosition(IDirect3DDevice8 *This, UINT x, UINT y,
                                                    DWORD flags) {
  (void)This;
  (void)x;
  (void)y;
  (void)flags;
}

static BOOL STDMETHODCALLTYPE dev8_ShowCursor(IDirect3DDevice8 *This, BOOL show) {
  BOOL old = DEV(This)->cursor_shown;
  DEV(This)->cursor_shown = show;
  return old;
}

/* Writes the values that the core chose (the size and the format of
 * the back buffer) to the presentation parameters of the program. */
static void give_params(const d3dc_swap *s, D3DPRESENT_PARAMETERS *pp) {
  pp->BackBufferWidth = s->pp.width;
  pp->BackBufferHeight = s->pp.height;
  pp->BackBufferFormat = (D3DFORMAT)s->pp.format;
  pp->BackBufferCount = s->pp.count;
}

static HRESULT STDMETHODCALLTYPE dev8_CreateAdditionalSwapChain(IDirect3DDevice8 *This,
                                                               D3DPRESENT_PARAMETERS *pp,
                                                               IDirect3DSwapChain8 **out) {
  d3dc_present p;
  d3dc_swap *s;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (!d3d8_present_params(&p, pp) || !p.windowed)
    return D3DERR_INVALIDCALL;
  hr = d3dc_swap_create(CORE(This), &p, &s);
  if (FAILED(hr))
    return hr;
  give_params(s, pp);
  *out = (IDirect3DSwapChain8 *)s;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_Reset(IDirect3DDevice8 *This, D3DPRESENT_PARAMETERS *pp) {
  d3d8_device *d = DEV(This);
  d3dc_present p;
  HRESULT hr;
  if (!d3d8_present_params(&p, pp))
    return D3DERR_INVALIDCALL;
  hr = d3dc_device_reset(d->core, &p);
  if (FAILED(hr))
    return hr;
  /* The states of Direct3D 8 go back to their defaults too. */
  free_state(&d->st);
  memset(&d->st, 0, sizeof(d->st));
  d->rec = NULL;
  give_params(d3dc_device_swap(d->core), pp);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_Present(IDirect3DDevice8 *This, CONST RECT *src,
                                             CONST RECT *dst, HWND hwnd, CONST RGNDATA *dirty) {
  (void)dirty;
  return d3dc_swap_present(d3dc_device_swap(CORE(This)), src, dst, hwnd);
}

static HRESULT STDMETHODCALLTYPE dev8_GetBackBuffer(IDirect3DDevice8 *This, UINT i,
                                                   D3DBACKBUFFER_TYPE type,
                                                   IDirect3DSurface8 **out) {
  return d3d8_back_buffer(d3dc_device_swap(CORE(This)), i, type, out);
}

static HRESULT STDMETHODCALLTYPE dev8_GetRasterStatus(IDirect3DDevice8 *This,
                                                     D3DRASTER_STATUS *rs) {
  if (!rs)
    return D3DERR_INVALIDCALL;
  d3dc_raster_status(CORE(This), &rs->InVBlank, &rs->ScanLine);
  return D3D_OK;
}

static void STDMETHODCALLTYPE dev8_SetGammaRamp(IDirect3DDevice8 *This, DWORD flags,
                                               CONST D3DGAMMARAMP *ramp) {
  (void)flags;
  if (ramp)
    d3dc_set_gamma(CORE(This), ramp->red);
}

static void STDMETHODCALLTYPE dev8_GetGammaRamp(IDirect3DDevice8 *This, D3DGAMMARAMP *ramp) {
  if (ramp)
    d3dc_get_gamma(CORE(This), ramp->red);
}

/* ---- Resources ---- */

/* Makes a texture of a kind and gives it as an interface pointer. */
static HRESULT make_tex(IDirect3DDevice8 *This, int kind, UINT w, UINT h, UINT depth,
                        UINT levels, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, void **out) {
  d3dc_res *t;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (pool > D3DPOOL_SYSTEMMEM ||
      ((usage & (D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL)) && pool != D3DPOOL_DEFAULT))
    return D3DERR_INVALIDCALL;
  hr = d3dc_tex_create(CORE(This), kind, w, h, depth, levels, usage, fmt, pool, &t);
  if (SUCCEEDED(hr))
    *out = t;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_CreateTexture(IDirect3DDevice8 *This, UINT w, UINT h,
                                                   UINT levels, DWORD usage, D3DFORMAT fmt,
                                                   D3DPOOL pool, IDirect3DTexture8 **out) {
  return make_tex(This, D3DC_TEXTURE, w, h, 1, levels, usage, fmt, pool, (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateVolumeTexture(IDirect3DDevice8 *This, UINT w, UINT h,
                                                         UINT depth, UINT levels, DWORD usage,
                                                         D3DFORMAT fmt, D3DPOOL pool,
                                                         IDirect3DVolumeTexture8 **out) {
  return make_tex(This, D3DC_VOLUMETEXTURE, w, h, depth, levels, usage, fmt, pool,
                  (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateCubeTexture(IDirect3DDevice8 *This, UINT edge,
                                                       UINT levels, DWORD usage, D3DFORMAT fmt,
                                                       D3DPOOL pool,
                                                       IDirect3DCubeTexture8 **out) {
  return make_tex(This, D3DC_CUBETEXTURE, edge, edge, 1, levels, usage, fmt, pool,
                  (void **)out);
}

/* Makes a buffer of a kind and gives it as an interface pointer. */
static HRESULT make_buf(IDirect3DDevice8 *This, int kind, UINT size, DWORD usage, DWORD fvf,
                        D3DFORMAT fmt, D3DPOOL pool, void **out) {
  d3dc_res *b;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (pool > D3DPOOL_SYSTEMMEM || !size)
    return D3DERR_INVALIDCALL;
  hr = d3dc_buf_create(CORE(This), kind, size, usage, fvf, fmt, pool, &b);
  if (SUCCEEDED(hr))
    *out = b;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_CreateVertexBuffer(IDirect3DDevice8 *This, UINT size,
                                                        DWORD usage, DWORD fvf, D3DPOOL pool,
                                                        IDirect3DVertexBuffer8 **out) {
  return make_buf(This, D3DC_VERTEXBUFFER, size, usage, fvf, D3DFMT_VERTEXDATA, pool,
                  (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateIndexBuffer(IDirect3DDevice8 *This, UINT size,
                                                       DWORD usage, D3DFORMAT fmt, D3DPOOL pool,
                                                       IDirect3DIndexBuffer8 **out) {
  if (fmt != D3DFMT_INDEX16 && fmt != D3DFMT_INDEX32) {
    if (out)
      *out = NULL;
    return D3DERR_INVALIDCALL;
  }
  return make_buf(This, D3DC_INDEXBUFFER, size, usage, 0, fmt, pool, (void **)out);
}

/* Makes a standalone surface and gives it as an interface pointer. */
static HRESULT make_surf(IDirect3DDevice8 *This, UINT w, UINT h, D3DFORMAT fmt, DWORD usage,
                         D3DPOOL pool, BOOL lockable, D3DMULTISAMPLE_TYPE ms,
                         IDirect3DSurface8 **out) {
  d3dc_surf *s;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (ms != D3DMULTISAMPLE_NONE)
    return D3DERR_INVALIDCALL;
  hr = d3dc_surf_create(CORE(This), w, h, fmt, usage, pool, lockable, &s);
  if (SUCCEEDED(hr))
    *out = (IDirect3DSurface8 *)s;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_CreateRenderTarget(IDirect3DDevice8 *This, UINT w, UINT h,
                                                        D3DFORMAT fmt, D3DMULTISAMPLE_TYPE ms,
                                                        BOOL lockable,
                                                        IDirect3DSurface8 **out) {
  return make_surf(This, w, h, fmt, D3DUSAGE_RENDERTARGET, D3DPOOL_DEFAULT, lockable, ms, out);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateDepthStencilSurface(IDirect3DDevice8 *This, UINT w,
                                                               UINT h, D3DFORMAT fmt,
                                                               D3DMULTISAMPLE_TYPE ms,
                                                               IDirect3DSurface8 **out) {
  return make_surf(This, w, h, fmt, D3DUSAGE_DEPTHSTENCIL, D3DPOOL_DEFAULT, FALSE, ms, out);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateImageSurface(IDirect3DDevice8 *This, UINT w, UINT h,
                                                        D3DFORMAT fmt,
                                                        IDirect3DSurface8 **out) {
  return make_surf(This, w, h, fmt, 0, D3DPOOL_SYSTEMMEM, TRUE, D3DMULTISAMPLE_NONE, out);
}

static HRESULT STDMETHODCALLTYPE dev8_CopyRects(IDirect3DDevice8 *This, IDirect3DSurface8 *src,
                                               CONST RECT *rects, UINT n,
                                               IDirect3DSurface8 *dst, CONST POINT *points) {
  d3dc_surf *s = d3d8_surf(src), *t = d3d8_surf(dst);
  (void)This;
  if (!s || !t || s == t)
    return D3DERR_INVALIDCALL;
  return d3dc_copy_rects(s, rects, n, t, points);
}

static HRESULT STDMETHODCALLTYPE dev8_UpdateTexture(IDirect3DDevice8 *This,
                                                   IDirect3DBaseTexture8 *src,
                                                   IDirect3DBaseTexture8 *dst) {
  d3dc_res *s = d3d8_res(src), *t = d3d8_res(dst);
  (void)This;
  if (!s || !t)
    return D3DERR_INVALIDCALL;
  return d3dc_update_texture(s, t);
}

static HRESULT STDMETHODCALLTYPE dev8_GetFrontBuffer(IDirect3DDevice8 *This,
                                                    IDirect3DSurface8 *dst) {
  d3dc_surf *s = d3d8_surf(dst);
  if (!s)
    return D3DERR_INVALIDCALL;
  return d3dc_front_buffer(CORE(This), s);
}

/* ---- Render targets and scenes ---- */

static HRESULT STDMETHODCALLTYPE dev8_SetRenderTarget(IDirect3DDevice8 *This,
                                                     IDirect3DSurface8 *rt,
                                                     IDirect3DSurface8 *ds) {
  d3dc_surf *r = rt ? d3d8_surf(rt) : d3dc_render_target(CORE(This));
  if (!r || (ds && !d3d8_surf(ds)))
    return D3DERR_INVALIDCALL;
  /* Direct3D 8: a NULL render target keeps the current one. */
  return d3dc_set_targets(CORE(This), r, ds ? d3d8_surf(ds) : NULL);
}

/* Gives a surface with a reference, or D3DERR_NOTFOUND for none. */
static HRESULT give_surf(d3dc_surf *s, IDirect3DSurface8 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = (IDirect3DSurface8 *)s;
  if (!s)
    return D3DERR_NOTFOUND;
  d3dc_surf_addref(s);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetRenderTarget(IDirect3DDevice8 *This,
                                                     IDirect3DSurface8 **out) {
  return give_surf(d3dc_render_target(CORE(This)), out);
}

static HRESULT STDMETHODCALLTYPE dev8_GetDepthStencilSurface(IDirect3DDevice8 *This,
                                                            IDirect3DSurface8 **out) {
  return give_surf(d3dc_depth_stencil(CORE(This)), out);
}

static HRESULT STDMETHODCALLTYPE dev8_BeginScene(IDirect3DDevice8 *This) {
  return d3dc_begin_scene(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev8_EndScene(IDirect3DDevice8 *This) {
  return d3dc_end_scene(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev8_Clear(IDirect3DDevice8 *This, DWORD n,
                                           CONST D3DRECT *rects, DWORD flags, D3DCOLOR color,
                                           float z, DWORD stencil) {
  return d3dc_clear(CORE(This), n, rects, flags, color, z, stencil);
}

/* ---- The fixed function states ---- */

static HRESULT STDMETHODCALLTYPE dev8_SetTransform(IDirect3DDevice8 *This,
                                                  D3DTRANSFORMSTATETYPE t, CONST D3DMATRIX *m) {
  if (!m)
    return D3DERR_INVALIDCALL;
  return d3dc_set_transform(CORE(This), (DWORD)t, (const float *)m);
}

static HRESULT STDMETHODCALLTYPE dev8_GetTransform(IDirect3DDevice8 *This,
                                                  D3DTRANSFORMSTATETYPE t, D3DMATRIX *m) {
  if (!m)
    return D3DERR_INVALIDCALL;
  return d3dc_get_transform(CORE(This), (DWORD)t, (float *)m);
}

static HRESULT STDMETHODCALLTYPE dev8_MultiplyTransform(IDirect3DDevice8 *This,
                                                       D3DTRANSFORMSTATETYPE t,
                                                       CONST D3DMATRIX *m) {
  if (!m)
    return D3DERR_INVALIDCALL;
  return d3dc_multiply_transform(CORE(This), (DWORD)t, (const float *)m);
}

static HRESULT STDMETHODCALLTYPE dev8_SetViewport(IDirect3DDevice8 *This,
                                                 CONST D3DVIEWPORT8 *vp) {
  return vp ? d3dc_set_viewport(CORE(This), vp) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_GetViewport(IDirect3DDevice8 *This, D3DVIEWPORT8 *vp) {
  return vp ? d3dc_get_viewport(CORE(This), vp) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_SetMaterial(IDirect3DDevice8 *This,
                                                 CONST D3DMATERIAL8 *m) {
  return m ? d3dc_set_material(CORE(This), m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_GetMaterial(IDirect3DDevice8 *This, D3DMATERIAL8 *m) {
  return m ? d3dc_get_material(CORE(This), m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_SetLight(IDirect3DDevice8 *This, DWORD i,
                                              CONST D3DLIGHT8 *l) {
  return l ? d3dc_set_light(CORE(This), i, l) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_GetLight(IDirect3DDevice8 *This, DWORD i, D3DLIGHT8 *l) {
  return l ? d3dc_get_light(CORE(This), i, l) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_LightEnable(IDirect3DDevice8 *This, DWORD i, BOOL on) {
  return d3dc_light_enable(CORE(This), i, on);
}

static HRESULT STDMETHODCALLTYPE dev8_GetLightEnable(IDirect3DDevice8 *This, DWORD i,
                                                    BOOL *on) {
  return on ? d3dc_get_light_enable(CORE(This), i, on) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_SetClipPlane(IDirect3DDevice8 *This, DWORD i,
                                                  CONST float *p) {
  return p ? d3dc_set_clip_plane(CORE(This), i, p) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_GetClipPlane(IDirect3DDevice8 *This, DWORD i, float *p) {
  return p ? d3dc_get_clip_plane(CORE(This), i, p) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_SetRenderState(IDirect3DDevice8 *This,
                                                    D3DRENDERSTATETYPE t, DWORD v) {
  return d3dc_set_rs(CORE(This), (DWORD)t, v);
}

static HRESULT STDMETHODCALLTYPE dev8_GetRenderState(IDirect3DDevice8 *This,
                                                    D3DRENDERSTATETYPE t, DWORD *v) {
  return v ? d3dc_get_rs(CORE(This), (DWORD)t, v) : D3DERR_INVALIDCALL;
}

/* ---- State blocks ---- */

static HRESULT STDMETHODCALLTYPE dev8_BeginStateBlock(IDirect3DDevice8 *This) {
  return d3dc_sb_begin(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev8_EndStateBlock(IDirect3DDevice8 *This, DWORD *token) {
  HRESULT hr;
  if (!token)
    return D3DERR_INVALIDCALL;
  hr = d3dc_sb_end(CORE(This), token);
  if (SUCCEEDED(hr))
    DEV(This)->rec = NULL;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_ApplyStateBlock(IDirect3DDevice8 *This, DWORD token) {
  return d3dc_sb_apply(CORE(This), token);
}

static HRESULT STDMETHODCALLTYPE dev8_CaptureStateBlock(IDirect3DDevice8 *This, DWORD token) {
  return d3dc_sb_capture(CORE(This), token);
}

static HRESULT STDMETHODCALLTYPE dev8_DeleteStateBlock(IDirect3DDevice8 *This, DWORD token) {
  return d3dc_sb_delete(CORE(This), token);
}

static HRESULT STDMETHODCALLTYPE dev8_CreateStateBlock(IDirect3DDevice8 *This,
                                                      D3DSTATEBLOCKTYPE t, DWORD *token) {
  if (!token || t < D3DSBT_ALL || t > D3DSBT_VERTEXSTATE)
    return D3DERR_INVALIDCALL;
  return d3dc_sb_create(CORE(This), (DWORD)t, token);
}

static HRESULT STDMETHODCALLTYPE dev8_SetClipStatus(IDirect3DDevice8 *This,
                                                   CONST D3DCLIPSTATUS8 *cs) {
  if (!cs)
    return D3DERR_INVALIDCALL;
  return d3dc_set_clip_status(CORE(This), cs->ClipUnion, cs->ClipIntersection);
}

static HRESULT STDMETHODCALLTYPE dev8_GetClipStatus(IDirect3DDevice8 *This,
                                                   D3DCLIPSTATUS8 *cs) {
  if (!cs)
    return D3DERR_INVALIDCALL;
  return d3dc_get_clip_status(CORE(This), &cs->ClipUnion, &cs->ClipIntersection);
}

/* ---- Textures and stages ---- */

static HRESULT STDMETHODCALLTYPE dev8_GetTexture(IDirect3DDevice8 *This, DWORD stage,
                                                IDirect3DBaseTexture8 **out) {
  d3dc_res *t;
  if (!out || stage >= D3DC_STAGES)
    return D3DERR_INVALIDCALL;
  t = d3dc_get_texture(CORE(This), stage);
  if (t)
    d3dc_res_addref(t);
  *out = (IDirect3DBaseTexture8 *)t;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetTexture(IDirect3DDevice8 *This, DWORD stage,
                                                IDirect3DBaseTexture8 *tex) {
  d3dc_res *t = d3d8_res(tex);
  if (stage >= D3DC_STAGES || (tex && !t))
    return D3DERR_INVALIDCALL;
  return d3dc_set_texture(CORE(This), stage, t);
}

static HRESULT STDMETHODCALLTYPE dev8_GetTextureStageState(IDirect3DDevice8 *This, DWORD stage,
                                                          D3DTEXTURESTAGESTATETYPE t,
                                                          DWORD *v) {
  return v ? d3dc_get_tss(CORE(This), stage, (DWORD)t, v) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_SetTextureStageState(IDirect3DDevice8 *This, DWORD stage,
                                                          D3DTEXTURESTAGESTATETYPE t,
                                                          DWORD v) {
  return d3dc_set_tss(CORE(This), stage, (DWORD)t, v);
}

static HRESULT STDMETHODCALLTYPE dev8_ValidateDevice(IDirect3DDevice8 *This, DWORD *passes) {
  return d3dc_validate(CORE(This), passes);
}

/* softgfx has no driver statistics. */
static HRESULT STDMETHODCALLTYPE dev8_GetInfo(IDirect3DDevice8 *This, DWORD id, void *data,
                                             DWORD size) {
  (void)This;
  (void)data;
  (void)size;
  return id >= 1 && id <= 4 ? E_FAIL : S_FALSE;
}

static HRESULT STDMETHODCALLTYPE dev8_SetPaletteEntries(IDirect3DDevice8 *This, UINT n,
                                                       CONST PALETTEENTRY *e) {
  return d3dc_set_palette(CORE(This), n, e);
}

static HRESULT STDMETHODCALLTYPE dev8_GetPaletteEntries(IDirect3DDevice8 *This, UINT n,
                                                       PALETTEENTRY *e) {
  return d3dc_get_palette(CORE(This), n, e);
}

static HRESULT STDMETHODCALLTYPE dev8_SetCurrentTexturePalette(IDirect3DDevice8 *This, UINT n) {
  return d3dc_set_current_palette(CORE(This), n);
}

static HRESULT STDMETHODCALLTYPE dev8_GetCurrentTexturePalette(IDirect3DDevice8 *This, UINT *n) {
  return d3dc_get_current_palette(CORE(This), n);
}

/* ---- Draws ---- */

static HRESULT STDMETHODCALLTYPE dev8_DrawPrimitive(IDirect3DDevice8 *This,
                                                   D3DPRIMITIVETYPE pt, UINT start,
                                                   UINT prims) {
  return draw(DEV(This), pt, start, d3dc_prim_verts((int)pt, prims), NULL, 0, 0, NULL, 0);
}

/* Gives the bytes of an index of the format f, or 0. */
static int index_size(D3DFORMAT f) {
  return f == D3DFMT_INDEX16 ? 2 : (f == D3DFMT_INDEX32 ? 4 : 0);
}

static HRESULT STDMETHODCALLTYPE dev8_DrawIndexedPrimitive(IDirect3DDevice8 *This,
                                                          D3DPRIMITIVETYPE pt, UINT min_index,
                                                          UINT nverts, UINT start,
                                                          UINT prims) {
  d3d8_device *d = DEV(This);
  d3dc_res *ib = d->st.ib;
  UINT n = d3dc_prim_verts((int)pt, prims);
  int isize;
  if (!ib || !n)
    return D3DERR_INVALIDCALL;
  isize = index_size((D3DFORMAT)ib->format);
  if (((UINT64)start + n) * (UINT)isize > ib->size)
    return D3DERR_INVALIDCALL;
  /* The indices count from the base vertex index of SetIndices. */
  return draw(d, pt, d->st.base, min_index + nverts, ib->data + (size_t)start * isize, isize, n,
              NULL, 0);
}

static HRESULT STDMETHODCALLTYPE dev8_DrawPrimitiveUP(IDirect3DDevice8 *This,
                                                     D3DPRIMITIVETYPE pt, UINT prims,
                                                     CONST void *data, UINT stride) {
  d3d8_device *d = DEV(This);
  HRESULT hr;
  if (!data || !stride)
    return D3DERR_INVALIDCALL;
  hr = draw(d, pt, 0, d3dc_prim_verts((int)pt, prims), NULL, 0, 0, data, stride);
  up_done(d);
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_DrawIndexedPrimitiveUP(IDirect3DDevice8 *This,
                                                            D3DPRIMITIVETYPE pt, UINT min_index,
                                                            UINT nverts, UINT prims,
                                                            CONST void *idx, D3DFORMAT fmt,
                                                            CONST void *data, UINT stride) {
  d3d8_device *d = DEV(This);
  int isize = index_size(fmt);
  UINT n = d3dc_prim_verts((int)pt, prims);
  HRESULT hr;
  if (!idx || !data || !stride || !isize || !n)
    return D3DERR_INVALIDCALL;
  hr = draw(d, pt, 0, min_index + nverts, idx, isize, n, data, stride);
  up_done(d);
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev8_ProcessVertices(IDirect3DDevice8 *This, UINT first,
                                                     UINT dst_first, UINT count,
                                                     IDirect3DVertexBuffer8 *dst, DWORD flags) {
  d3d8_device *d = DEV(This);
  d3dc_elem e[D3DC_MAX_ELEMS];
  d3dc_res *b = d3d8_res(dst);
  int ne;
  if (!b || !count)
    return D3DERR_INVALIDCALL;
  /* The values start at vertex 0; the core reads from vertex first. */
  ne = make_elems(d, 0, first + count, NULL, 0, e);
  if (ne < 0)
    return D3DERR_INVALIDCALL;
  return d3dc_process_vertices(d->core, e, ne, first, count, b, dst_first, flags);
}

/* ---- Vertex shaders ---- */

/* Copies count DWORDs of src to new memory. */
static DWORD *copy_tokens(const DWORD *src, UINT count) {
  DWORD *p = (DWORD *)malloc(count * sizeof(DWORD));
  if (p)
    memcpy(p, src, count * sizeof(DWORD));
  return p;
}

/* Puts p in the first free entry of a handle list. Gives the index + 1,
 * or 0. */
static UINT add_entry(void ***list, UINT *n, void *p) {
  UINT i;
  void **l;
  for (i = 0; i < *n; i++)
    if (!(*list)[i]) {
      (*list)[i] = p;
      return i + 1;
    }
  l = (void **)realloc(*list, (*n + 1) * sizeof(void *));
  if (!l)
    return 0;
  l[*n] = p;
  *list = l;
  return ++*n;
}

/* Gives 1 when the shader function func (or NULL) is of shader model 1.
 * Direct3D 8 does not accept the later shader models. */
static int sm1_only(const DWORD *func) {
  return !func || ((func[0] >> 8) & 0xFF) < 2;
}

static HRESULT STDMETHODCALLTYPE dev8_CreateVertexShader(IDirect3DDevice8 *This,
                                                        CONST DWORD *decl, CONST DWORD *func,
                                                        DWORD *handle, DWORD usage) {
  d3d8_device *d = DEV(This);
  d3d8_vshader *vs;
  UINT ntok, ne, i;
  HRESULT hr;
  (void)usage;
  if (!decl || !handle || !sm1_only(func))
    return D3DERR_INVALIDCALL;
  ntok = parse_decl(decl, NULL, &ne);
  if (!ntok)
    return D3DERR_INVALIDCALL;
  vs = (d3d8_vshader *)calloc(1, sizeof(*vs));
  if (!vs)
    return E_OUTOFMEMORY;
  if (func) {
    hr = d3dc_shader_create(d->core, func, 0, &vs->sh);
    if (FAILED(hr)) {
      free(vs);
      return hr;
    }
  }
  vs->decl = copy_tokens(decl, ntok);
  vs->decl_size = ntok * sizeof(DWORD);
  vs->elems = (d3d8_decl_elem *)calloc(ne ? ne : 1, sizeof(*vs->elems));
  i = vs->decl && vs->elems ? add_entry((void ***)&d->vshaders, &d->nvshaders, vs) : 0;
  if (!i) {
    free_vshader(vs);
    return E_OUTOFMEMORY;
  }
  parse_decl(decl, vs->elems, &vs->nelems);
  *handle = (DWORD)(i << 1) | 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetVertexShader(IDirect3DDevice8 *This, DWORD h) {
  d3d8_device *d = DEV(This);
  d3d8_sb *mark;
  d3d8_state *st;
  d3d8_vshader *vs = vshader(d, h);
  if (h & 1) {
    if (!vs)
      return D3DERR_INVALIDCALL;
  } else if (!d3dc_fvf_size(h)) {
    return D3DERR_INVALIDCALL;
  }
  st = target(d, &mark);
  st->vs = h;
  if (mark)
    mark->vs_on = 1;
  if (vs) /* the declaration loads its constants */
    decl_consts(vs->decl, st);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetVertexShader(IDirect3DDevice8 *This, DWORD *h) {
  if (!h)
    return D3DERR_INVALIDCALL;
  *h = DEV(This)->st.vs;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_DeleteVertexShader(IDirect3DDevice8 *This, DWORD h) {
  d3d8_device *d = DEV(This);
  d3d8_vshader *vs = vshader(d, h);
  if (!vs)
    return D3DERR_INVALIDCALL;
  d->vshaders[(h >> 1) - 1] = NULL;
  if (d->st.vs == h)
    d->st.vs = 0;
  free_vshader(vs);
  return D3D_OK;
}

/* Sets count constants of 4 floats from register reg. */
static HRESULT set_consts(d3d8_device *d, int pixel, DWORD reg, const void *data, DWORD count) {
  d3d8_sb *mark;
  d3d8_state *st;
  UINT max = pixel ? D3D8_PS_CONSTS : D3D8_VS_CONSTS;
  if (!data || reg >= max || count > max - reg)
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  memcpy(pixel ? st->psc[reg] : st->vsc[reg], data, count * 4 * sizeof(float));
  if (mark)
    memset((pixel ? mark->psc_on : mark->vsc_on) + reg, 1, count);
  return D3D_OK;
}

/* Gives count constants of 4 floats from register reg. */
static HRESULT get_consts(d3d8_device *d, int pixel, DWORD reg, void *data, DWORD count) {
  UINT max = pixel ? D3D8_PS_CONSTS : D3D8_VS_CONSTS;
  if (!data || reg >= max || count > max - reg)
    return D3DERR_INVALIDCALL;
  memcpy(data, pixel ? d->st.psc[reg] : d->st.vsc[reg], count * 4 * sizeof(float));
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetVertexShaderConstant(IDirect3DDevice8 *This, DWORD reg,
                                                             CONST void *data, DWORD count) {
  return set_consts(DEV(This), 0, reg, data, count);
}

static HRESULT STDMETHODCALLTYPE dev8_GetVertexShaderConstant(IDirect3DDevice8 *This, DWORD reg,
                                                             void *data, DWORD count) {
  return get_consts(DEV(This), 0, reg, data, count);
}

/* Gives a token list: its size when data is NULL, else a copy. */
static HRESULT give_tokens(const DWORD *tok, DWORD bytes, void *data, DWORD *size) {
  if (!size)
    return D3DERR_INVALIDCALL;
  if (!tok) {
    *size = 0;
    return D3D_OK;
  }
  if (data) {
    if (*size < bytes)
      return D3DERR_MOREDATA;
    memcpy(data, tok, bytes);
  }
  *size = bytes;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetVertexShaderDeclaration(IDirect3DDevice8 *This,
                                                                DWORD h, void *data,
                                                                DWORD *size) {
  d3d8_vshader *vs = vshader(DEV(This), h);
  return vs ? give_tokens(vs->decl, vs->decl_size, data, size) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_GetVertexShaderFunction(IDirect3DDevice8 *This, DWORD h,
                                                             void *data, DWORD *size) {
  d3d8_vshader *vs = vshader(DEV(This), h);
  UINT bytes = 0;
  const DWORD *f;
  if (!vs)
    return D3DERR_INVALIDCALL;
  f = vs->sh ? d3dc_shader_func(vs->sh, &bytes) : NULL;
  return give_tokens(f, bytes, data, size);
}

/* ---- Streams and indices ---- */

static HRESULT STDMETHODCALLTYPE dev8_SetStreamSource(IDirect3DDevice8 *This, UINT n,
                                                     IDirect3DVertexBuffer8 *vb, UINT stride) {
  d3d8_device *d = DEV(This);
  d3d8_sb *mark;
  d3d8_state *st;
  d3dc_res *b = d3d8_res(vb);
  if (n >= D3DC_STREAMS || (vb && (!b || b->kind != D3DC_VERTEXBUFFER)))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  set_ref(&st->streams[n].vb, b);
  st->streams[n].stride = stride;
  if (mark)
    mark->stream_on[n] = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetStreamSource(IDirect3DDevice8 *This, UINT n,
                                                     IDirect3DVertexBuffer8 **vb, UINT *stride) {
  d3d8_stream *s;
  if (n >= D3DC_STREAMS || !vb || !stride)
    return D3DERR_INVALIDCALL;
  s = &DEV(This)->st.streams[n];
  if (s->vb)
    d3dc_res_addref(s->vb);
  *vb = (IDirect3DVertexBuffer8 *)s->vb;
  *stride = s->stride;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetIndices(IDirect3DDevice8 *This,
                                                IDirect3DIndexBuffer8 *ib, UINT base) {
  d3d8_device *d = DEV(This);
  d3d8_sb *mark;
  d3d8_state *st;
  d3dc_res *b = d3d8_res(ib);
  if (ib && (!b || b->kind != D3DC_INDEXBUFFER))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  set_ref(&st->ib, b);
  st->base = base;
  if (mark)
    mark->ib_on = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetIndices(IDirect3DDevice8 *This,
                                                IDirect3DIndexBuffer8 **ib, UINT *base) {
  d3d8_device *d = DEV(This);
  if (!ib || !base)
    return D3DERR_INVALIDCALL;
  if (d->st.ib)
    d3dc_res_addref(d->st.ib);
  *ib = (IDirect3DIndexBuffer8 *)d->st.ib;
  *base = d->st.base;
  return D3D_OK;
}

/* ---- Pixel shaders ---- */

static HRESULT STDMETHODCALLTYPE dev8_CreatePixelShader(IDirect3DDevice8 *This,
                                                       CONST DWORD *func, DWORD *handle) {
  d3d8_device *d = DEV(This);
  d3d8_pshader *ps;
  HRESULT hr;
  UINT i;
  if (!func || !handle || !sm1_only(func))
    return D3DERR_INVALIDCALL;
  ps = (d3d8_pshader *)calloc(1, sizeof(*ps));
  if (!ps)
    return E_OUTOFMEMORY;
  hr = d3dc_shader_create(d->core, func, 1, &ps->sh);
  if (FAILED(hr)) {
    free(ps);
    return hr;
  }
  i = add_entry((void ***)&d->pshaders, &d->npshaders, ps);
  if (!i) {
    d3dc_shader_free(ps->sh);
    free(ps);
    return E_OUTOFMEMORY;
  }
  *handle = i;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetPixelShader(IDirect3DDevice8 *This, DWORD h) {
  d3d8_device *d = DEV(This);
  d3d8_sb *mark;
  d3d8_state *st;
  if (h && !pshader(d, h))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  st->ps = h;
  if (mark)
    mark->ps_on = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_GetPixelShader(IDirect3DDevice8 *This, DWORD *h) {
  if (!h)
    return D3DERR_INVALIDCALL;
  *h = DEV(This)->st.ps;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_DeletePixelShader(IDirect3DDevice8 *This, DWORD h) {
  d3d8_device *d = DEV(This);
  d3d8_pshader *ps = pshader(d, h);
  if (!ps)
    return D3DERR_INVALIDCALL;
  d->pshaders[h - 1] = NULL;
  if (d->st.ps == h)
    d->st.ps = 0;
  d3dc_shader_free(ps->sh);
  free(ps);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev8_SetPixelShaderConstant(IDirect3DDevice8 *This, DWORD reg,
                                                            CONST void *data, DWORD count) {
  return set_consts(DEV(This), 1, reg, data, count);
}

static HRESULT STDMETHODCALLTYPE dev8_GetPixelShaderConstant(IDirect3DDevice8 *This, DWORD reg,
                                                            void *data, DWORD count) {
  return get_consts(DEV(This), 1, reg, data, count);
}

static HRESULT STDMETHODCALLTYPE dev8_GetPixelShaderFunction(IDirect3DDevice8 *This, DWORD h,
                                                            void *data, DWORD *size) {
  d3d8_pshader *ps = pshader(DEV(This), h);
  UINT bytes = 0;
  const DWORD *f;
  if (!ps)
    return D3DERR_INVALIDCALL;
  f = d3dc_shader_func(ps->sh, &bytes);
  return give_tokens(f, bytes, data, size);
}

/* ---- Patches: softgfx has no tessellator (the capabilities give no
 * patch support). ---- */

static HRESULT STDMETHODCALLTYPE dev8_DrawRectPatch(IDirect3DDevice8 *This, UINT h,
                                                   CONST float *segs,
                                                   CONST D3DRECTPATCH_INFO *info) {
  (void)This;
  (void)h;
  (void)segs;
  (void)info;
  return D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_DrawTriPatch(IDirect3DDevice8 *This, UINT h,
                                                  CONST float *segs,
                                                  CONST D3DTRIPATCH_INFO *info) {
  (void)This;
  (void)h;
  (void)segs;
  (void)info;
  return D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev8_DeletePatch(IDirect3DDevice8 *This, UINT h) {
  (void)This;
  (void)h;
  return D3DERR_INVALIDCALL;
}

static const IDirect3DDevice8Vtbl dev8_vtbl = {
    dev8_QueryInterface,
    dev8_AddRef,
    dev8_Release,
    dev8_TestCooperativeLevel,
    dev8_GetAvailableTextureMem,
    dev8_ResourceManagerDiscardBytes,
    dev8_GetDirect3D,
    dev8_GetDeviceCaps,
    dev8_GetDisplayMode,
    dev8_GetCreationParameters,
    dev8_SetCursorProperties,
    dev8_SetCursorPosition,
    dev8_ShowCursor,
    dev8_CreateAdditionalSwapChain,
    dev8_Reset,
    dev8_Present,
    dev8_GetBackBuffer,
    dev8_GetRasterStatus,
    dev8_SetGammaRamp,
    dev8_GetGammaRamp,
    dev8_CreateTexture,
    dev8_CreateVolumeTexture,
    dev8_CreateCubeTexture,
    dev8_CreateVertexBuffer,
    dev8_CreateIndexBuffer,
    dev8_CreateRenderTarget,
    dev8_CreateDepthStencilSurface,
    dev8_CreateImageSurface,
    dev8_CopyRects,
    dev8_UpdateTexture,
    dev8_GetFrontBuffer,
    dev8_SetRenderTarget,
    dev8_GetRenderTarget,
    dev8_GetDepthStencilSurface,
    dev8_BeginScene,
    dev8_EndScene,
    dev8_Clear,
    dev8_SetTransform,
    dev8_GetTransform,
    dev8_MultiplyTransform,
    dev8_SetViewport,
    dev8_GetViewport,
    dev8_SetMaterial,
    dev8_GetMaterial,
    dev8_SetLight,
    dev8_GetLight,
    dev8_LightEnable,
    dev8_GetLightEnable,
    dev8_SetClipPlane,
    dev8_GetClipPlane,
    dev8_SetRenderState,
    dev8_GetRenderState,
    dev8_BeginStateBlock,
    dev8_EndStateBlock,
    dev8_ApplyStateBlock,
    dev8_CaptureStateBlock,
    dev8_DeleteStateBlock,
    dev8_CreateStateBlock,
    dev8_SetClipStatus,
    dev8_GetClipStatus,
    dev8_GetTexture,
    dev8_SetTexture,
    dev8_GetTextureStageState,
    dev8_SetTextureStageState,
    dev8_ValidateDevice,
    dev8_GetInfo,
    dev8_SetPaletteEntries,
    dev8_GetPaletteEntries,
    dev8_SetCurrentTexturePalette,
    dev8_GetCurrentTexturePalette,
    dev8_DrawPrimitive,
    dev8_DrawIndexedPrimitive,
    dev8_DrawPrimitiveUP,
    dev8_DrawIndexedPrimitiveUP,
    dev8_ProcessVertices,
    dev8_CreateVertexShader,
    dev8_SetVertexShader,
    dev8_GetVertexShader,
    dev8_DeleteVertexShader,
    dev8_SetVertexShaderConstant,
    dev8_GetVertexShaderConstant,
    dev8_GetVertexShaderDeclaration,
    dev8_GetVertexShaderFunction,
    dev8_SetStreamSource,
    dev8_GetStreamSource,
    dev8_SetIndices,
    dev8_GetIndices,
    dev8_CreatePixelShader,
    dev8_SetPixelShader,
    dev8_GetPixelShader,
    dev8_DeletePixelShader,
    dev8_SetPixelShaderConstant,
    dev8_GetPixelShaderConstant,
    dev8_GetPixelShaderFunction,
    dev8_DrawRectPatch,
    dev8_DrawTriPatch,
    dev8_DeletePatch};

/* Makes a device for the Direct3D 8 object d3d. */
HRESULT d3d8_device_create(IDirect3D8 *d3d, D3DDEVTYPE type, HWND focus, DWORD flags,
                           D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **out) {
  d3d8_device *d;
  d3dc_present p;
  HRESULT hr;
  DWORD vp = flags & (D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_HARDWARE_VERTEXPROCESSING |
                      D3DCREATE_MIXED_VERTEXPROCESSING);
  /* The flags must give one type of vertex processing. */
  if (!vp || (vp & (vp - 1)) || !d3d8_present_params(&p, pp))
    return D3DERR_INVALIDCALL;
  d = (d3d8_device *)calloc(1, sizeof(*d));
  if (!d)
    return E_OUTOFMEMORY;
  d->lpVtbl = &dev8_vtbl;
  d->d3d = d3d;
  d->cp.AdapterOrdinal = 0;
  d->cp.DeviceType = type;
  d->cp.hFocusWindow = focus;
  d->cp.BehaviorFlags = flags;
  d->cursor_shown = FALSE;
  hr = d3dc_device_create(d, dev8_free, &d3d8_vtbls, focus, &p, &d->core);
  if (FAILED(hr)) {
    free(d);
    return hr;
  }
  IDirect3D8_AddRef(d3d);
  d3dc_device_sb_ext(d->core, &sb_ext, d);
  give_params(d3dc_device_swap(d->core), pp);
  *out = (IDirect3DDevice8 *)d;
  return D3D_OK;
}
