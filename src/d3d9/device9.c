/* device9.c - IDirect3DDevice9 and IDirect3DDevice9Ex, and the small
 * objects of the device: the vertex declarations, the shaders, the
 * queries and the state blocks.
 *
 * The device keeps the states of Direct3D 9 that the core does not have:
 * the vertex declaration or the FVF code, the vertex streams, the
 * indices, the shaders and their constants, the sampler states, and the
 * textures of the samplers that the core does not have. It sends the
 * other methods to the core. A draw makes the vertex values (d3dc_elem)
 * from the streams and the declaration.
 *
 * The sampler states of the first D3DC_STAGES samplers go to the
 * texture stage states of the core, which has them in the numbers of
 * Direct3D 8.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "d3d9_int.h"

D3D9_METHODS_BEGIN

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

#define IDEV IDirect3DDevice9Ex
#define DEV(p) ((d3d9_device *)(void *)(p))
#define CORE(p) (DEV(p)->core)

/* Gives 1 when riid is the IID iid. */
static int is_iid(REFIID riid, const GUID *iid) {
  return memcmp(riid, iid, sizeof(GUID)) == 0;
}

/* ---- The child objects ---- */

/* Fills the header of a child object of the device d with one program
 * reference. */
static void child_init(d3d9_child *c, const void *vtbl, d3dc_device *d,
                       void (*destroy)(d3d9_child *)) {
  c->lpVtbl = vtbl;
  c->ref = 1;
  c->bind = 0;
  c->dev = d;
  c->destroy = destroy;
  d3dc_device_addref(d);
}

/* Gives the object for IUnknown and the IID own. */
static HRESULT child_qi(d3d9_child *c, REFIID riid, const GUID *own, void **ppv) {
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, own)) {
    c->ref++;
    *ppv = c;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Removes a program reference. The last one removes the device
 * reference, and frees the object when no state binds it. */
static ULONG child_release(d3d9_child *c) {
  d3dc_device *d = c->dev;
  ULONG r = --c->ref;
  if (r)
    return r;
  if (!c->bind)
    c->destroy(c);
  d3dc_device_release(d);
  return 0;
}

/* Gives the device of a child with a reference. */
static HRESULT child_device(d3d9_child *c, IDirect3DDevice9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = (IDirect3DDevice9 *)d3dc_device_iface(c->dev);
  d3dc_device_addref(c->dev);
  return D3D_OK;
}

/* Adds a program reference to a bound object. The first one gets the
 * device reference again. */
static void give_child(d3d9_child *c) {
  if (!c->ref++)
    d3dc_device_addref(c->dev);
}

/* Replaces the bound object *slot with c. */
static void bind_child(d3d9_child **slot, d3d9_child *c) {
  d3d9_child *old = *slot;
  if (c)
    c->bind++;
  *slot = c;
  if (old && !--old->bind && !old->ref)
    old->destroy(old);
}

/* Makes the methods of IUnknown and GetDevice of a child interface I
 * (prefix P) with the IID own. */
#define CHILD_METHODS(P, I, own)                                                                   \
  static HRESULT STDMETHODCALLTYPE P##_QueryInterface(I *This, REFIID riid, void **ppv) {          \
    return child_qi((d3d9_child *)(void *)This, riid, &own, ppv);                                  \
  }                                                                                                \
  static ULONG STDMETHODCALLTYPE P##_AddRef(I *This) {                                             \
    return ++((d3d9_child *)(void *)This)->ref;                                                    \
  }                                                                                                \
  static ULONG STDMETHODCALLTYPE P##_Release(I *This) {                                            \
    return child_release((d3d9_child *)(void *)This);                                              \
  }                                                                                                \
  static HRESULT STDMETHODCALLTYPE P##_GetDevice(I *This, IDirect3DDevice9 **out) {                \
    return child_device((d3d9_child *)(void *)This, out);                                          \
  }

#define CHILD_VTBL(P) P##_QueryInterface, P##_AddRef, P##_Release, P##_GetDevice

/* ---- Vertex declarations ---- */

/* The bytes of a value of each D3DDECLTYPE. */
static const BYTE decl_sizes[D3DDECLTYPE_UNUSED] = {4, 8, 12, 16, 4, 4, 4, 8, 4,
                                                    4, 8, 4, 8,  4,  4, 4, 8};

static void decl_destroy(d3d9_child *c) {
  free(((d3d9_decl *)(void *)c)->elems);
  free(c);
}

CHILD_METHODS(decl9, IDirect3DVertexDeclaration9, IID_IDirect3DVertexDeclaration9)

/* Gives the elements with D3DDECL_END: the number when pElement is
 * NULL. */
static HRESULT STDMETHODCALLTYPE decl9_GetDeclaration(IDirect3DVertexDeclaration9 *This,
                                                     D3DVERTEXELEMENT9 *e, UINT *n) {
  static const D3DVERTEXELEMENT9 end = D3DDECL_END();
  d3d9_decl *dc = (d3d9_decl *)(void *)This;
  if (!n)
    return D3DERR_INVALIDCALL;
  if (e) {
    memcpy(e, dc->elems, dc->n * sizeof(*e));
    e[dc->n] = end;
  }
  *n = dc->n + 1;
  return D3D_OK;
}

static const IDirect3DVertexDeclaration9Vtbl decl9_vtbl = {CHILD_VTBL(decl9),
                                                           decl9_GetDeclaration};

/* Makes a declaration of n elements (fvf: the FVF code that made it, or
 * 0). Gives NULL when an element is not correct or there is no memory. */
static d3d9_decl *decl_create(d3dc_device *d, const D3DVERTEXELEMENT9 *e, UINT n, DWORD fvf) {
  d3d9_decl *dc;
  UINT i;
  if (n > MAXD3DDECLLENGTH)
    return NULL;
  for (i = 0; i < n; i++)
    if (e[i].Stream >= D3DC_STREAMS || e[i].Type >= D3DDECLTYPE_UNUSED ||
        e[i].Usage > MAXD3DDECLUSAGE || e[i].UsageIndex > MAXD3DDECLUSAGEINDEX ||
        e[i].Method != D3DDECLMETHOD_DEFAULT || (e[i].Offset & 3))
      return NULL;
  dc = (d3d9_decl *)calloc(1, sizeof(*dc));
  if (!dc)
    return NULL;
  dc->elems = (D3DVERTEXELEMENT9 *)malloc((n ? n : 1) * sizeof(*e));
  if (!dc->elems) {
    free(dc);
    return NULL;
  }
  memcpy(dc->elems, e, n * sizeof(*e));
  dc->n = n;
  dc->fvf = fvf;
  child_init(&dc->c, &decl9_vtbl, d, decl_destroy);
  return dc;
}

/* Makes the declaration of an FVF code. Gives NULL when the code is not
 * correct. */
static d3d9_decl *decl_from_fvf(d3dc_device *d, DWORD fvf) {
  static const BYTE buf[512]; /* the base of the offsets */
  d3dc_elem v[D3DC_MAX_ELEMS];
  D3DVERTEXELEMENT9 e[D3DC_MAX_ELEMS];
  int i, n = d3dc_fvf_elems(fvf, buf, 0, v);
  if (n < 0)
    return NULL;
  for (i = 0; i < n; i++) {
    e[i].Stream = 0;
    e[i].Offset = (WORD)(v[i].data - buf);
    e[i].Type = (BYTE)v[i].type;
    e[i].Method = D3DDECLMETHOD_DEFAULT;
    e[i].Usage = (BYTE)v[i].usage;
    e[i].UsageIndex = (BYTE)v[i].index;
  }
  return decl_create(d, e, (UINT)n, fvf);
}

/* ---- Shaders ---- */

static void shader_destroy(d3d9_child *c) {
  d3dc_shader_free(((d3d9_shader *)(void *)c)->sh);
  free(c);
}

/* Gives the tokens of a shader: the size when data is NULL. */
static HRESULT shader_function(d3d9_child *c, void *data, UINT *size) {
  UINT bytes;
  const DWORD *f = d3dc_shader_func(((d3d9_shader *)(void *)c)->sh, &bytes);
  if (!size)
    return D3DERR_INVALIDCALL;
  if (data) {
    if (*size < bytes)
      return D3DERR_INVALIDCALL;
    memcpy(data, f, bytes);
  }
  *size = bytes;
  return D3D_OK;
}

CHILD_METHODS(vs9, IDirect3DVertexShader9, IID_IDirect3DVertexShader9)
CHILD_METHODS(ps9, IDirect3DPixelShader9, IID_IDirect3DPixelShader9)

static HRESULT STDMETHODCALLTYPE vs9_GetFunction(IDirect3DVertexShader9 *This, void *data,
                                                UINT *size) {
  return shader_function((d3d9_child *)(void *)This, data, size);
}

static HRESULT STDMETHODCALLTYPE ps9_GetFunction(IDirect3DPixelShader9 *This, void *data,
                                                UINT *size) {
  return shader_function((d3d9_child *)(void *)This, data, size);
}

static const IDirect3DVertexShader9Vtbl vs9_vtbl = {CHILD_VTBL(vs9), vs9_GetFunction};
static const IDirect3DPixelShader9Vtbl ps9_vtbl = {CHILD_VTBL(ps9), ps9_GetFunction};

/* Makes a shader of the function func (pixel 1: a pixel shader). */
static HRESULT shader_create(IDEV *This, const DWORD *func, int pixel, void **out) {
  d3d9_shader *s;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (!func)
    return D3DERR_INVALIDCALL;
  s = (d3d9_shader *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  hr = d3dc_shader_create(CORE(This), func, pixel, &s->sh);
  if (FAILED(hr)) {
    free(s);
    return hr;
  }
  child_init(&s->c, pixel ? (const void *)&ps9_vtbl : (const void *)&vs9_vtbl, CORE(This),
             shader_destroy);
  *out = s;
  return D3D_OK;
}

/* ---- Queries ---- */

/* Gives the bytes of the data of a query type, or 0 for a type that
 * softgfx does not have. */
static DWORD query_size(D3DQUERYTYPE t) {
  switch (t) {
  case D3DQUERYTYPE_EVENT:
  case D3DQUERYTYPE_TIMESTAMPDISJOINT:
    return sizeof(BOOL);
  case D3DQUERYTYPE_OCCLUSION:
    return sizeof(DWORD);
  case D3DQUERYTYPE_TIMESTAMP:
  case D3DQUERYTYPE_TIMESTAMPFREQ:
    return sizeof(UINT64);
  case D3DQUERYTYPE_VCACHE:
    return sizeof(D3DDEVINFO_VCACHE);
  case D3DQUERYTYPE_VERTEXSTATS:
    return sizeof(D3DDEVINFO_D3DVERTEXSTATS);
  default:
    return 0;
  }
}

/* Gives the time in nanoseconds of the processor clock. */
static UINT64 now_ns(void) {
  return (UINT64)clock() * (1000000000ULL / (UINT64)CLOCKS_PER_SEC);
}

#define QUERY(p) ((d3d9_query *)(void *)(p))

static void query_destroy(d3d9_child *c) {
  d3dc_query_free(c->dev, QUERY(c)->gl);
  free(c);
}

CHILD_METHODS(q9, IDirect3DQuery9, IID_IDirect3DQuery9)

static D3DQUERYTYPE STDMETHODCALLTYPE q9_GetType(IDirect3DQuery9 *This) {
  return QUERY(This)->type;
}

static DWORD STDMETHODCALLTYPE q9_GetDataSize(IDirect3DQuery9 *This) {
  return query_size(QUERY(This)->type);
}

/* Starts or ends a query. Only the occlusion and the disjoint queries
 * have a start. */
static HRESULT STDMETHODCALLTYPE q9_Issue(IDirect3DQuery9 *This, DWORD flags) {
  d3d9_query *q = QUERY(This);
  int occ = q->type == D3DQUERYTYPE_OCCLUSION;
  if (flags == D3DISSUE_BEGIN) {
    if (!occ && q->type != D3DQUERYTYPE_TIMESTAMPDISJOINT)
      return D3DERR_INVALIDCALL;
    if (occ && !q->begun && FAILED(d3dc_query_mark(q->c.dev, q->gl, 1)))
      return D3DERR_INVALIDCALL;
    q->begun = 1;
    q->issued = 0;
    return D3D_OK;
  }
  if (flags != D3DISSUE_END)
    return D3DERR_INVALIDCALL;
  if (occ) {
    /* An end without a start counts no draws. */
    if (!q->begun)
      d3dc_query_mark(q->c.dev, q->gl, 1);
    d3dc_query_mark(q->c.dev, q->gl, 0);
  }
  if (q->type == D3DQUERYTYPE_TIMESTAMP)
    q->value = now_ns();
  q->begun = 0;
  q->issued = 1;
  return D3D_OK;
}

/* Gives the data of a query. softgfx draws at once, so the data of an
 * ended query is ready. */
static HRESULT STDMETHODCALLTYPE q9_GetData(IDirect3DQuery9 *This, void *data, DWORD size,
                                           DWORD flags) {
  d3d9_query *q = QUERY(This);
  DWORD need = query_size(q->type);
  union {
    BOOL b;
    DWORD dw;
    UINT64 u64;
    D3DDEVINFO_VCACHE vc;
    D3DDEVINFO_D3DVERTEXSTATS vs;
  } v;
  (void)flags;
  if (q->begun)
    return S_FALSE;
  if (size && (!data || size < need))
    return D3DERR_INVALIDCALL;
  memset(&v, 0, sizeof(v));
  switch (q->type) {
  case D3DQUERYTYPE_EVENT:
    v.b = TRUE;
    break;
  case D3DQUERYTYPE_OCCLUSION:
    if (q->issued && FAILED(d3dc_query_result(q->c.dev, q->gl, &v.dw)))
      return D3DERR_INVALIDCALL;
    break;
  case D3DQUERYTYPE_TIMESTAMP:
    v.u64 = q->value;
    break;
  case D3DQUERYTYPE_TIMESTAMPFREQ:
    v.u64 = 1000000000ULL;
    break;
  case D3DQUERYTYPE_VCACHE:
    v.vc.Pattern = MAKEFOURCC('C', 'A', 'C', 'H');
    v.vc.OptMethod = 1;
    v.vc.CacheSize = 16;
    v.vc.MagicNumber = 7;
    break;
  default: /* the disjoint query (FALSE) and the vertex statistics */
    break;
  }
  if (size)
    memcpy(data, &v, need);
  return D3D_OK;
}

static const IDirect3DQuery9Vtbl q9_vtbl = {CHILD_VTBL(q9), q9_GetType, q9_GetDataSize,
                                            q9_Issue, q9_GetData};

/* ---- State block objects ---- */

static void sblock_destroy(d3d9_child *c) {
  d3dc_sb_delete(c->dev, ((d3d9_sblock *)(void *)c)->token);
  free(c);
}

CHILD_METHODS(sb9, IDirect3DStateBlock9, IID_IDirect3DStateBlock9)

static HRESULT STDMETHODCALLTYPE sb9_Capture(IDirect3DStateBlock9 *This) {
  d3d9_sblock *b = (d3d9_sblock *)(void *)This;
  return d3dc_sb_capture(b->c.dev, b->token);
}

static HRESULT STDMETHODCALLTYPE sb9_Apply(IDirect3DStateBlock9 *This) {
  d3d9_sblock *b = (d3d9_sblock *)(void *)This;
  return d3dc_sb_apply(b->c.dev, b->token);
}

static const IDirect3DStateBlock9Vtbl sb9_vtbl = {CHILD_VTBL(sb9), sb9_Capture, sb9_Apply};

/* Gives the object of the core block token. Deletes the block when
 * there is no memory. */
static HRESULT sblock_give(d3dc_device *d, DWORD token, IDirect3DStateBlock9 **out) {
  d3d9_sblock *b = (d3d9_sblock *)calloc(1, sizeof(*b));
  if (!b) {
    d3dc_sb_delete(d, token);
    return E_OUTOFMEMORY;
  }
  b->token = token;
  child_init(&b->c, &sb9_vtbl, d, sblock_destroy);
  *out = (IDirect3DStateBlock9 *)(void *)b;
  return D3D_OK;
}

/* ---- The states of Direct3D 9 in the state blocks ---- */

/* The kinds of shader constants. */
enum { K_VSF, K_VSI, K_VSB, K_PSF, K_PSI, K_PSB, K_COUNT };

/* The data of a state block: a copy of the states and the marks of the
 * states that the block keeps. */
typedef struct d3d9_sb {
  d3d9_state st;
  BYTE decl_on, vs_on, ps_on, ib_on, scissor_on;
  BYTE stream_on[D3DC_STREAMS];
  BYTE vsc_on[D3D9_VS_CONSTS], vsi_on[D3D9_INT_CONSTS], vsb_on[D3D9_BOOL_CONSTS];
  BYTE psc_on[D3D9_PS_CONSTS], psi_on[D3D9_INT_CONSTS], psb_on[D3D9_BOOL_CONSTS];
  BYTE samp_on[D3D9_SAMPLERS][D3D9_SAMP_STATES];
  BYTE tex_on[D3D9_SAMPLERS];
} d3d9_sb;

/* The layout of each kind of constants: the field of the values in
 * d3d9_state, the field of the marks in d3d9_sb, the number of
 * registers and the bytes of a register. */
static const struct {
  size_t val, mark;
  UINT count, size;
} consts[K_COUNT] = {
    {offsetof(d3d9_state, vsc), offsetof(d3d9_sb, vsc_on), D3D9_VS_CONSTS, 16},
    {offsetof(d3d9_state, vsi), offsetof(d3d9_sb, vsi_on), D3D9_INT_CONSTS, 16},
    {offsetof(d3d9_state, vsb), offsetof(d3d9_sb, vsb_on), D3D9_BOOL_CONSTS, sizeof(BOOL)},
    {offsetof(d3d9_state, psc), offsetof(d3d9_sb, psc_on), D3D9_PS_CONSTS, 16},
    {offsetof(d3d9_state, psi), offsetof(d3d9_sb, psi_on), D3D9_INT_CONSTS, 16},
    {offsetof(d3d9_state, psb), offsetof(d3d9_sb, psb_on), D3D9_BOOL_CONSTS, sizeof(BOOL)}};

/* Gives the address of register reg of the constants of kind k. */
static BYTE *const_at(d3d9_state *st, int k, UINT reg) {
  return (BYTE *)st + consts[k].val + (size_t)reg * consts[k].size;
}

/* Gives the state that the setters change: the block that the device
 * records, or the device. Sets *mark to the marks of the block, or to
 * NULL. */
static d3d9_state *target(d3d9_device *d, d3d9_sb **mark) {
  *mark = d3dc_sb_recording(d->core) ? d->rec : NULL;
  return *mark ? &(*mark)->st : &d->st;
}

/* Replaces the resource reference *slot with r. */
static void set_res(d3dc_res **slot, d3dc_res *r) {
  if (r)
    d3dc_res_addref(r);
  if (*slot)
    d3dc_res_release(*slot);
  *slot = r;
}

#define BIND(slot, obj) bind_child((d3d9_child **)(void *)&(slot), (d3d9_child *)(void *)(obj))

/* Copies the marked states of the block b from src to dst. A NULL
 * block copies all the states. */
static void copy_state(d3d9_state *dst, const d3d9_state *src, const d3d9_sb *b) {
  int i, k, s;
  if (!b || b->decl_on) {
    BIND(dst->decl, src->decl);
    dst->fvf = src->fvf;
  }
  if (!b || b->vs_on)
    BIND(dst->vs, src->vs);
  if (!b || b->ps_on)
    BIND(dst->ps, src->ps);
  for (i = 0; i < D3DC_STREAMS; i++)
    if (!b || b->stream_on[i]) {
      set_res(&dst->streams[i].vb, src->streams[i].vb);
      dst->streams[i].offset = src->streams[i].offset;
      dst->streams[i].stride = src->streams[i].stride;
      dst->streams[i].freq = src->streams[i].freq;
    }
  if (!b || b->ib_on)
    set_res(&dst->ib, src->ib);
  for (k = 0; k < K_COUNT; k++)
    for (i = 0; i < (int)consts[k].count; i++)
      if (!b || ((const BYTE *)b + consts[k].mark)[i])
        memcpy(const_at(dst, k, (UINT)i), const_at((d3d9_state *)src, k, (UINT)i),
               consts[k].size);
  for (s = 0; s < D3D9_SAMPLERS; s++) {
    for (i = 0; i < D3D9_SAMP_STATES; i++)
      if (!b || b->samp_on[s][i])
        dst->samp[s][i] = src->samp[s][i];
    if (!b || b->tex_on[s])
      set_res(&dst->tex[s], src->tex[s]);
  }
  if (!b || b->scissor_on)
    dst->scissor = src->scissor;
}

/* Releases the references of a state. */
static void free_state(d3d9_state *s) {
  int i;
  BIND(s->decl, NULL);
  BIND(s->vs, NULL);
  BIND(s->ps, NULL);
  for (i = 0; i < D3DC_STREAMS; i++)
    set_res(&s->streams[i].vb, NULL);
  set_res(&s->ib, NULL);
  for (i = 0; i < D3D9_SAMPLERS; i++)
    set_res(&s->tex[i], NULL);
}

/* Sets the default states of Direct3D 9. */
static void init_state(d3d9_state *s) {
  int i;
  memset(s, 0, sizeof(*s));
  for (i = 0; i < D3DC_STREAMS; i++)
    s->streams[i].freq = 1;
  for (i = 0; i < D3D9_SAMPLERS; i++) {
    DWORD *t = s->samp[i];
    t[D3DSAMP_ADDRESSU] = t[D3DSAMP_ADDRESSV] = t[D3DSAMP_ADDRESSW] = D3DTADDRESS_WRAP;
    t[D3DSAMP_MAGFILTER] = t[D3DSAMP_MINFILTER] = D3DTEXF_POINT;
    t[D3DSAMP_MIPFILTER] = D3DTEXF_NONE;
    t[D3DSAMP_MAXANISOTROPY] = 1;
    t[D3DSAMP_DMAPOFFSET] = 256;
  }
}

/* Makes the data of a block of the type t (0: a recorded block). */
static void *sb_create(void *user, DWORD t) {
  d3d9_device *d = (d3d9_device *)user;
  d3d9_sb *b = (d3d9_sb *)calloc(1, sizeof(*b));
  int all = t == D3DSBT_ALL, pixel = all || t == D3DSBT_PIXELSTATE,
      vertex = all || t == D3DSBT_VERTEXSTATE;
  if (!b)
    return NULL;
  init_state(&b->st);
  if (pixel) {
    b->ps_on = 1;
    memset(b->psc_on, 1, sizeof(b->psc_on));
    memset(b->psi_on, 1, sizeof(b->psi_on));
    memset(b->psb_on, 1, sizeof(b->psb_on));
    memset(b->samp_on, 1, sizeof(b->samp_on));
  }
  if (vertex) {
    b->vs_on = b->decl_on = 1;
    memset(b->vsc_on, 1, sizeof(b->vsc_on));
    memset(b->vsi_on, 1, sizeof(b->vsi_on));
    memset(b->vsb_on, 1, sizeof(b->vsb_on));
  }
  if (all) {
    b->ib_on = b->scissor_on = 1;
    memset(b->stream_on, 1, sizeof(b->stream_on));
    memset(b->tex_on, 1, sizeof(b->tex_on));
  }
  if (!t)
    d->rec = b; /* BeginStateBlock: the setters change this block */
  return b;
}

/* Copies the states of the device to the block. */
static void sb_capture(void *user, void *data) {
  d3d9_sb *b = (d3d9_sb *)data;
  copy_state(&b->st, &((d3d9_device *)user)->st, b);
}

/* Sets the states of the block in the device. */
static void sb_apply(void *user, void *data) {
  d3d9_device *d = (d3d9_device *)user;
  d3d9_sb *b = (d3d9_sb *)data;
  copy_state(&d->st, &b->st, b);
  if (b->scissor_on)
    d3dc_set_scissor(d->core, &d->st.scissor);
}

/* Frees the data of a block. */
static void sb_destroy(void *user, void *data) {
  d3d9_device *d = (d3d9_device *)user;
  d3d9_sb *b = (d3d9_sb *)data;
  if (d->rec == b)
    d->rec = NULL;
  free_state(&b->st);
  free(b);
}

static const d3dc_sb_ext sb_ext = {sb_create, sb_capture, sb_apply, sb_destroy};

/* ---- Draws ---- */

/* Gives the address of a value at the offset off of vertex first of a
 * stream, and checks that the stream has count vertices from it with
 * size bytes of the value. up is the data of DrawPrimitiveUP for stream
 * 0, or NULL. inst is the instance of an instanced draw. */
static const BYTE *stream_at(d3d9_device *d, UINT s, UINT first, UINT count, UINT off, UINT size,
                             const void *up, UINT up_stride, UINT inst, UINT *stride) {
  const d3d9_stream *st = &d->st.streams[s];
  UINT64 end;
  if (up && s == 0) {
    *stride = up_stride;
    return (const BYTE *)up + (size_t)first * up_stride + off;
  }
  if (!st->vb)
    return NULL;
  if (st->freq & D3DSTREAMSOURCE_INSTANCEDATA) {
    /* One value for each div instances. */
    UINT div = st->freq & 0x3FFFFFFF;
    first = div ? inst / div : 0;
    count = 1;
    *stride = 0;
  } else {
    *stride = st->stride;
  }
  end = (UINT64)st->offset + (UINT64)(first + count - 1) * st->stride + off + size;
  if (end > st->vb->size)
    return NULL;
  return st->vb->data + st->offset + (size_t)first * st->stride + off;
}

/* Gives 1 for a usage that the fixed function pipeline reads. */
static int fixed_usage(int u) {
  return u <= D3DDECLUSAGE_TEXCOORD || u == D3DDECLUSAGE_POSITIONT || u == D3DDECLUSAGE_COLOR;
}

/* Makes the vertex values of a draw of count vertices from vertex first
 * of the streams, for the instance inst. With a vertex shader, each
 * value goes to the input register that the shader declares for its
 * usage. Gives the number of values, or -1. */
static int make_elems(d3d9_device *d, UINT first, UINT count, const void *up, UINT up_stride,
                      UINT inst, int shader, d3dc_elem *e) {
  const d3d9_state *st = &d->st;
  d3dc_shader *vs = shader && st->vs ? st->vs->sh : NULL;
  int n = 0, i, ne;
  if (!count)
    return -1;
  if (!st->decl) {
    /* An FVF code: one stream. */
    UINT size = d3dc_fvf_size(st->fvf), stride;
    const BYTE *p = size ? stream_at(d, 0, first, count, 0, size, up, up_stride, inst, &stride)
                         : NULL;
    if (!p)
      return -1;
    ne = d3dc_fvf_elems(st->fvf, p, stride, e);
  } else {
    ne = 0;
    for (i = 0; i < (int)st->decl->n; i++) {
      const D3DVERTEXELEMENT9 *v = &st->decl->elems[i];
      UINT stride;
      const BYTE *p;
      if (!vs && !fixed_usage(v->Usage))
        continue;
      if (ne >= D3DC_MAX_ELEMS)
        return -1;
      p = stream_at(d, v->Stream, first, count, v->Offset, decl_sizes[v->Type], up, up_stride,
                    inst, &stride);
      if (!p)
        return -1;
      e[ne].data = p;
      e[ne].stride = stride;
      e[ne].type = v->Type;
      e[ne].usage = v->Usage;
      e[ne].index = v->UsageIndex;
      ne++;
    }
  }
  if (ne < 0 || !vs)
    return ne;
  /* A vertex shader reads the input registers of its dcl instructions. */
  for (i = 0; i < ne; i++) {
    int reg = d3dc_shader_dcl(vs, e[i].usage, e[i].index);
    if (reg < 0)
      continue;
    e[n] = e[i];
    e[n].usage = D3DC_USAGE_REGISTER;
    e[n++].index = reg;
  }
  return n;
}

/* The texture stage state of Direct3D 8 of each sampler state, or 0
 * for a state that the core does not have. */
static const BYTE samp_tss[D3D9_SAMP_STATES] = {0, 13, 14, 25, 15, 16, 17, 18, 19, 20, 21, 33, 0, 0};

/* Gives the texture units to the samplers that the pixel shader ps
 * reads, when a sampler and its unit are not the same (a shader that
 * reads the samplers 8 to 15). */
static void map_samplers(d3d9_device *d, const d3dc_shader *ps) {
  uint32_t used = d3dc_shader_samplers(ps);
  int n;
  for (n = 0; n < D3D9_PS_SAMPLERS; n++) {
    int u = d3dc_shader_unit(ps, n);
    if (!(used & (1u << n)) || u == n)
      continue;
    d3dc_set_unit_texture(d->core, (DWORD)u,
                          n < D3DC_STAGES ? d3dc_get_texture(d->core, (DWORD)n) : d->st.tex[n],
                          samp_tss, d->st.samp[n], D3D9_SAMP_STATES);
  }
}

/* Draws count vertices from vertex first, with nidx indices idx of isize
 * bytes, or without indices when idx is NULL. An indexed draw with
 * D3DSTREAMSOURCE_INDEXEDDATA in stream 0 draws the instances. */
static HRESULT draw(d3d9_device *d, D3DPRIMITIVETYPE pt, UINT first, UINT count,
                    const void *idx, int isize, UINT nidx, const void *up, UINT up_stride) {
  d3dc_elem e[D3DC_MAX_ELEMS];
  d3d9_state *st = &d->st;
  UINT inst, ninst = 1;
  HRESULT hr = D3D_OK;
  if (!count)
    return D3DERR_INVALIDCALL;
  if (idx && !up && (st->streams[0].freq & D3DSTREAMSOURCE_INDEXEDDATA))
    ninst = st->streams[0].freq & 0x3FFFFFFF;
  {
    /* Shader model 2 and 3 read all the constants. */
    d3dc_shader *vs = st->vs ? st->vs->sh : NULL, *ps = st->ps ? st->ps->sh : NULL;
    d3dc_set_shaders(d->core, vs, st->vsc[0], d3dc_shader_glsl(vs) ? D3D9_VS_CONSTS : D3DC_VS_CONSTS,
                     ps, st->psc[0], d3dc_shader_glsl(ps) ? D3D9_PS_CONSTS : D3DC_PS_CONSTS);
    d3dc_set_shader_ib(d->core, st->vsi[0], (const int *)st->vsb, st->psi[0], (const int *)st->psb);
    map_samplers(d, ps);
  }
  for (inst = 0; inst < ninst && SUCCEEDED(hr); inst++) {
    int ne = make_elems(d, first, count, up, up_stride, inst, 1, e);
    if (ne < 0)
      return D3DERR_INVALIDCALL;
    hr = d3dc_draw(d->core, (int)pt, e, ne, count, idx, isize, nidx);
  }
  return hr;
}

/* Removes stream 0 and the indices after a draw with the data of the
 * program (DrawPrimitiveUP and DrawIndexedPrimitiveUP). */
static void up_done(d3d9_device *d) {
  set_res(&d->st.streams[0].vb, NULL);
  d->st.streams[0].offset = d->st.streams[0].stride = 0;
  set_res(&d->st.ib, NULL);
}

/* ---- IUnknown ---- */

static HRESULT STDMETHODCALLTYPE dev9_QueryInterface(IDEV *This, REFIID riid, void **ppv) {
  if (!ppv)
    return D3DERR_INVALIDCALL;
  if (is_iid(riid, &iid_unknown) || is_iid(riid, &IID_IDirect3DDevice9) ||
      (DEV(This)->ex && is_iid(riid, &IID_IDirect3DDevice9Ex))) {
    d3dc_device_addref(CORE(This));
    *ppv = This;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE dev9_AddRef(IDEV *This) {
  return d3dc_device_addref(CORE(This));
}

static ULONG STDMETHODCALLTYPE dev9_Release(IDEV *This) {
  return d3dc_device_release(CORE(This));
}

/* Frees the device object after the last reference of the core device. */
static void dev9_free(void *iface) {
  d3d9_device *d = DEV(iface);
  free_state(&d->st);
  IDirect3D9Ex_Release(d->d3d);
  free(d);
}

/* ---- The device and the display ---- */

static HRESULT STDMETHODCALLTYPE dev9_TestCooperativeLevel(IDEV *This) {
  (void)This;
  return D3D_OK;
}

/* softgfx keeps the textures in system memory. */
static UINT STDMETHODCALLTYPE dev9_GetAvailableTextureMem(IDEV *This) {
  (void)This;
  return 256u << 20;
}

static HRESULT STDMETHODCALLTYPE dev9_EvictManagedResources(IDEV *This) {
  (void)This;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetDirect3D(IDEV *This, IDirect3D9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  IDirect3D9Ex_AddRef(DEV(This)->d3d);
  *out = (IDirect3D9 *)DEV(This)->d3d;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetDeviceCaps(IDEV *This, D3DCAPS9 *caps) {
  if (!caps)
    return D3DERR_INVALIDCALL;
  d3d9_caps(caps, DEV(This)->cp.DeviceType);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetDisplayMode(IDEV *This, UINT swap, D3DDISPLAYMODE *m) {
  if (swap)
    return D3DERR_INVALIDCALL;
  return IDirect3D9Ex_GetAdapterDisplayMode(DEV(This)->d3d, 0, m);
}

static HRESULT STDMETHODCALLTYPE dev9_GetCreationParameters(IDEV *This,
                                                           D3DDEVICE_CREATION_PARAMETERS *p) {
  if (!p)
    return D3DERR_INVALIDCALL;
  *p = DEV(This)->cp;
  return D3D_OK;
}

/* softgfx has no hardware cursor: the cursor methods keep the values
 * only. */
static HRESULT STDMETHODCALLTYPE dev9_SetCursorProperties(IDEV *This, UINT x, UINT y,
                                                         IDirect3DSurface9 *bmp) {
  (void)This;
  (void)x;
  (void)y;
  return d3d9_surf(bmp) ? D3D_OK : D3DERR_INVALIDCALL;
}

static void STDMETHODCALLTYPE dev9_SetCursorPosition(IDEV *This, int x, int y, DWORD flags) {
  (void)This;
  (void)x;
  (void)y;
  (void)flags;
}

static BOOL STDMETHODCALLTYPE dev9_ShowCursor(IDEV *This, BOOL show) {
  BOOL old = DEV(This)->cursor_shown;
  DEV(This)->cursor_shown = show;
  return old;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateAdditionalSwapChain(IDEV *This,
                                                               D3DPRESENT_PARAMETERS *pp,
                                                               IDirect3DSwapChain9 **out) {
  d3dc_present p;
  d3dc_swap *s;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (!d3d9_present_params(&p, pp, DEV(This)->ex) || !p.windowed)
    return D3DERR_INVALIDCALL;
  hr = d3dc_swap_create(CORE(This), &p, &s);
  if (FAILED(hr))
    return hr;
  d3d9_give_params(s, pp);
  *out = (IDirect3DSwapChain9 *)s;
  return D3D_OK;
}

/* Gives the implicit swap chain (softgfx has one adapter in its
 * group). */
static HRESULT STDMETHODCALLTYPE dev9_GetSwapChain(IDEV *This, UINT i, IDirect3DSwapChain9 **out) {
  d3dc_swap *s = d3dc_device_swap(CORE(This));
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (i)
    return D3DERR_INVALIDCALL;
  d3dc_swap_addref(s);
  *out = (IDirect3DSwapChain9 *)s;
  return D3D_OK;
}

static UINT STDMETHODCALLTYPE dev9_GetNumberOfSwapChains(IDEV *This) {
  (void)This;
  return 1;
}

static HRESULT STDMETHODCALLTYPE dev9_Reset(IDEV *This, D3DPRESENT_PARAMETERS *pp) {
  d3d9_device *d = DEV(This);
  d3dc_present p;
  HRESULT hr;
  if (!d3d9_present_params(&p, pp, d->ex))
    return D3DERR_INVALIDCALL;
  hr = d3dc_device_reset(d->core, &p);
  if (FAILED(hr))
    return hr;
  /* The states of Direct3D 9 go back to their defaults too. */
  free_state(&d->st);
  init_state(&d->st);
  d3dc_get_scissor(d->core, &d->st.scissor);
  d->rec = NULL;
  d3d9_give_params(d3dc_device_swap(d->core), pp);
  return D3D_OK;
}

/* Counts a present of the device of the core device d. */
void d3d9_count_present(d3dc_device *d) {
  DEV(d3dc_device_iface(d))->present_count++;
}

/* Gives the present count of the device of the core device d. */
UINT d3d9_present_count(d3dc_device *d) {
  return DEV(d3dc_device_iface(d))->present_count;
}

static HRESULT STDMETHODCALLTYPE dev9_Present(IDEV *This, CONST RECT *src, CONST RECT *dst,
                                             HWND hwnd, CONST RGNDATA *dirty) {
  HRESULT hr;
  (void)dirty;
  hr = d3dc_swap_present(d3dc_device_swap(CORE(This)), src, dst, hwnd);
  if (SUCCEEDED(hr))
    DEV(This)->present_count++;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_GetBackBuffer(IDEV *This, UINT swap, UINT i,
                                                   D3DBACKBUFFER_TYPE type,
                                                   IDirect3DSurface9 **out) {
  if (swap) {
    if (out)
      *out = NULL;
    return D3DERR_INVALIDCALL;
  }
  return d3d9_back_buffer(d3dc_device_swap(CORE(This)), i, type, out);
}

static HRESULT STDMETHODCALLTYPE dev9_GetRasterStatus(IDEV *This, UINT swap,
                                                     D3DRASTER_STATUS *rs) {
  if (!rs || swap)
    return D3DERR_INVALIDCALL;
  d3dc_raster_status(CORE(This), &rs->InVBlank, &rs->ScanLine);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetDialogBoxMode(IDEV *This, BOOL on) {
  (void)This;
  (void)on;
  return D3D_OK;
}

static void STDMETHODCALLTYPE dev9_SetGammaRamp(IDEV *This, UINT swap, DWORD flags,
                                               CONST D3DGAMMARAMP *ramp) {
  (void)flags;
  if (ramp && !swap)
    d3dc_set_gamma(CORE(This), ramp->red);
}

static void STDMETHODCALLTYPE dev9_GetGammaRamp(IDEV *This, UINT swap, D3DGAMMARAMP *ramp) {
  if (ramp && !swap)
    d3dc_get_gamma(CORE(This), ramp->red);
}

/* ---- Resources ---- */

/* Makes a texture of a kind and gives it as an interface pointer. A
 * texture of D3DUSAGE_AUTOGENMIPMAP gets all its levels. */
static HRESULT make_tex(IDEV *This, int kind, UINT w, UINT h, UINT depth, UINT levels,
                        DWORD usage, D3DFORMAT fmt, D3DPOOL pool, HANDLE *shared, void **out) {
  d3dc_res *t;
  HRESULT hr;
  int autogen = (usage & D3DUSAGE_AUTOGENMIPMAP) != 0;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (shared || pool > D3DPOOL_SCRATCH ||
      ((usage & (D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL)) && pool != D3DPOOL_DEFAULT))
    return D3DERR_INVALIDCALL;
  if (autogen && (levels > 1 || pool == D3DPOOL_SYSTEMMEM || kind == D3DC_VOLUMETEXTURE ||
                  d3dc_format_dxt(fmt)))
    return D3DERR_INVALIDCALL;
  hr = d3dc_tex_create(CORE(This), kind, w, h, depth, autogen ? 0 : levels, usage, fmt, pool, &t);
  if (FAILED(hr))
    return hr;
  if (autogen) {
    t->autogen = 1;
    t->autogen_filter = D3DTEXF_LINEAR;
  }
  *out = t;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateTexture(IDEV *This, UINT w, UINT h, UINT levels,
                                                   DWORD usage, D3DFORMAT fmt, D3DPOOL pool,
                                                   IDirect3DTexture9 **out, HANDLE *shared) {
  return make_tex(This, D3DC_TEXTURE, w, h, 1, levels, usage, fmt, pool, shared, (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateVolumeTexture(IDEV *This, UINT w, UINT h, UINT depth,
                                                         UINT levels, DWORD usage,
                                                         D3DFORMAT fmt, D3DPOOL pool,
                                                         IDirect3DVolumeTexture9 **out,
                                                         HANDLE *shared) {
  return make_tex(This, D3DC_VOLUMETEXTURE, w, h, depth, levels, usage, fmt, pool, shared,
                  (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateCubeTexture(IDEV *This, UINT edge, UINT levels,
                                                       DWORD usage, D3DFORMAT fmt, D3DPOOL pool,
                                                       IDirect3DCubeTexture9 **out,
                                                       HANDLE *shared) {
  return make_tex(This, D3DC_CUBETEXTURE, edge, edge, 1, levels, usage, fmt, pool, shared,
                  (void **)out);
}

/* Makes a buffer of a kind and gives it as an interface pointer. */
static HRESULT make_buf(IDEV *This, int kind, UINT size, DWORD usage, DWORD fvf, D3DFORMAT fmt,
                        D3DPOOL pool, HANDLE *shared, void **out) {
  d3dc_res *b;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (shared || pool > D3DPOOL_SYSTEMMEM || !size)
    return D3DERR_INVALIDCALL;
  hr = d3dc_buf_create(CORE(This), kind, size, usage, fvf, fmt, pool, &b);
  if (SUCCEEDED(hr))
    *out = b;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateVertexBuffer(IDEV *This, UINT size, DWORD usage,
                                                        DWORD fvf, D3DPOOL pool,
                                                        IDirect3DVertexBuffer9 **out,
                                                        HANDLE *shared) {
  return make_buf(This, D3DC_VERTEXBUFFER, size, usage, fvf, D3DFMT_VERTEXDATA, pool, shared,
                  (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateIndexBuffer(IDEV *This, UINT size, DWORD usage,
                                                       D3DFORMAT fmt, D3DPOOL pool,
                                                       IDirect3DIndexBuffer9 **out,
                                                       HANDLE *shared) {
  if (fmt != D3DFMT_INDEX16 && fmt != D3DFMT_INDEX32) {
    if (out)
      *out = NULL;
    return D3DERR_INVALIDCALL;
  }
  return make_buf(This, D3DC_INDEXBUFFER, size, usage, 0, fmt, pool, shared, (void **)out);
}

/* Makes a standalone surface and gives it as an interface pointer. */
static HRESULT make_surf(IDEV *This, UINT w, UINT h, D3DFORMAT fmt, DWORD usage, D3DPOOL pool,
                         BOOL lockable, D3DMULTISAMPLE_TYPE ms, HANDLE *shared,
                         IDirect3DSurface9 **out) {
  d3dc_surf *s;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (ms != D3DMULTISAMPLE_NONE || shared || pool == D3DPOOL_MANAGED || pool > D3DPOOL_SCRATCH)
    return D3DERR_INVALIDCALL;
  hr = d3dc_surf_create(CORE(This), w, h, fmt, usage, pool, lockable, &s);
  if (SUCCEEDED(hr))
    *out = (IDirect3DSurface9 *)s;
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateRenderTarget(IDEV *This, UINT w, UINT h,
                                                        D3DFORMAT fmt, D3DMULTISAMPLE_TYPE ms,
                                                        DWORD quality, BOOL lockable,
                                                        IDirect3DSurface9 **out,
                                                        HANDLE *shared) {
  (void)quality;
  return make_surf(This, w, h, fmt, D3DUSAGE_RENDERTARGET, D3DPOOL_DEFAULT, lockable, ms, shared,
                   out);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateDepthStencilSurface(IDEV *This, UINT w, UINT h,
                                                               D3DFORMAT fmt,
                                                               D3DMULTISAMPLE_TYPE ms,
                                                               DWORD quality, BOOL discard,
                                                               IDirect3DSurface9 **out,
                                                               HANDLE *shared) {
  (void)quality;
  (void)discard;
  return make_surf(This, w, h, fmt, D3DUSAGE_DEPTHSTENCIL, D3DPOOL_DEFAULT, FALSE, ms, shared,
                   out);
}

/* Copies a rectangle of a surface to a point of another surface of the
 * same format. */
static HRESULT STDMETHODCALLTYPE dev9_UpdateSurface(IDEV *This, IDirect3DSurface9 *src,
                                                   CONST RECT *sr, IDirect3DSurface9 *dst,
                                                   CONST POINT *dp) {
  d3dc_surf *s = d3d9_surf(src), *t = d3d9_surf(dst);
  RECT full;
  (void)This;
  if (!s || !t || s == t)
    return D3DERR_INVALIDCALL;
  if (!sr) {
    full.left = full.top = 0;
    full.right = (LONG)s->width;
    full.bottom = (LONG)s->height;
    sr = &full;
  }
  return d3dc_copy_rects(s, sr, 1, t, dp);
}

static HRESULT STDMETHODCALLTYPE dev9_UpdateTexture(IDEV *This, IDirect3DBaseTexture9 *src,
                                                   IDirect3DBaseTexture9 *dst) {
  d3dc_res *s = d3d9_res(src), *t = d3d9_res(dst);
  HRESULT hr;
  (void)This;
  if (!s || !t)
    return D3DERR_INVALIDCALL;
  hr = d3dc_update_texture(s, t);
  if (SUCCEEDED(hr) && t->autogen)
    d3d9_gen_mips(t);
  return hr;
}

/* Copies a render target to a system memory surface of the same size
 * and format. */
static HRESULT STDMETHODCALLTYPE dev9_GetRenderTargetData(IDEV *This, IDirect3DSurface9 *rt,
                                                         IDirect3DSurface9 *dst) {
  d3dc_surf *s = d3d9_surf(rt), *t = d3d9_surf(dst);
  (void)This;
  if (!s || !t || s->width != t->width || s->height != t->height)
    return D3DERR_INVALIDCALL;
  return d3dc_copy_rects(s, NULL, 0, t, NULL);
}

static HRESULT STDMETHODCALLTYPE dev9_GetFrontBufferData(IDEV *This, UINT swap,
                                                        IDirect3DSurface9 *dst) {
  d3dc_surf *s = d3d9_surf(dst);
  if (!s || swap)
    return D3DERR_INVALIDCALL;
  return d3dc_front_buffer(CORE(This), s);
}

static HRESULT STDMETHODCALLTYPE dev9_StretchRect(IDEV *This, IDirect3DSurface9 *src,
                                                 CONST RECT *sr, IDirect3DSurface9 *dst,
                                                 CONST RECT *dr, D3DTEXTUREFILTERTYPE filter) {
  d3dc_surf *s = d3d9_surf(src), *t = d3d9_surf(dst);
  (void)This;
  if (!s || !t || filter > D3DTEXF_LINEAR)
    return D3DERR_INVALIDCALL;
  return d3dc_stretch_rect(s, sr, t, dr, filter == D3DTEXF_LINEAR);
}

static HRESULT STDMETHODCALLTYPE dev9_ColorFill(IDEV *This, IDirect3DSurface9 *surf,
                                               CONST RECT *r, D3DCOLOR c) {
  d3dc_surf *s = d3d9_surf(surf);
  (void)This;
  if (!s || s->pool != D3DPOOL_DEFAULT)
    return D3DERR_INVALIDCALL;
  return d3dc_color_fill(s, r, c);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateOffscreenPlainSurface(IDEV *This, UINT w, UINT h,
                                                                 D3DFORMAT fmt, D3DPOOL pool,
                                                                 IDirect3DSurface9 **out,
                                                                 HANDLE *shared) {
  return make_surf(This, w, h, fmt, 0, pool, TRUE, D3DMULTISAMPLE_NONE, shared, out);
}

/* ---- Render targets and scenes ---- */

/* Sets the render target 0 (softgfx has one). The viewport and the
 * scissor rectangle become the full target. */
static HRESULT STDMETHODCALLTYPE dev9_SetRenderTarget(IDEV *This, DWORD i,
                                                     IDirect3DSurface9 *rt) {
  d3d9_device *d = DEV(This);
  d3dc_surf *r = d3d9_surf(rt);
  HRESULT hr;
  if (i >= D3D9_RTS || (!i && !r) || (rt && !r))
    return D3DERR_INVALIDCALL;
  if (i)
    return d3dc_set_render_target(d->core, i, r);
  hr = d3dc_set_targets(d->core, r, d3dc_depth_stencil(d->core));
  if (SUCCEEDED(hr))
    d3dc_get_scissor(d->core, &d->st.scissor);
  return hr;
}

/* Gives a surface with a reference, or D3DERR_NOTFOUND for none. */
static HRESULT give_surf(d3dc_surf *s, IDirect3DSurface9 **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = (IDirect3DSurface9 *)s;
  if (!s)
    return D3DERR_NOTFOUND;
  d3dc_surf_addref(s);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetRenderTarget(IDEV *This, DWORD i,
                                                     IDirect3DSurface9 **out) {
  if (i >= D3D9_RTS) {
    if (out)
      *out = NULL;
    return D3DERR_INVALIDCALL;
  }
  return give_surf(d3dc_get_render_target(CORE(This), i), out);
}

/* Sets the depth stencil surface. Direct3D 9 keeps the viewport and the
 * scissor rectangle. */
static HRESULT STDMETHODCALLTYPE dev9_SetDepthStencilSurface(IDEV *This,
                                                            IDirect3DSurface9 *ds) {
  d3d9_device *d = DEV(This);
  d3dc_surf *s = d3d9_surf(ds);
  D3DVIEWPORT9 vp;
  HRESULT hr;
  if (ds && !s)
    return D3DERR_INVALIDCALL;
  d3dc_get_viewport(d->core, &vp);
  hr = d3dc_set_targets(d->core, d3dc_render_target(d->core), s);
  if (SUCCEEDED(hr)) {
    d3dc_set_viewport(d->core, &vp);
    d3dc_set_scissor(d->core, &d->st.scissor);
  }
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_GetDepthStencilSurface(IDEV *This,
                                                            IDirect3DSurface9 **out) {
  return give_surf(d3dc_depth_stencil(CORE(This)), out);
}

static HRESULT STDMETHODCALLTYPE dev9_BeginScene(IDEV *This) {
  return d3dc_begin_scene(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev9_EndScene(IDEV *This) {
  return d3dc_end_scene(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev9_Clear(IDEV *This, DWORD n, CONST D3DRECT *rects,
                                           DWORD flags, D3DCOLOR color, float z, DWORD stencil) {
  return d3dc_clear(CORE(This), n, rects, flags, color, z, stencil);
}

/* ---- The fixed function states ---- */

static HRESULT STDMETHODCALLTYPE dev9_SetTransform(IDEV *This, D3DTRANSFORMSTATETYPE t,
                                                  CONST D3DMATRIX *m) {
  return m ? d3dc_set_transform(CORE(This), (DWORD)t, (const float *)m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetTransform(IDEV *This, D3DTRANSFORMSTATETYPE t,
                                                  D3DMATRIX *m) {
  return m ? d3dc_get_transform(CORE(This), (DWORD)t, (float *)m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_MultiplyTransform(IDEV *This, D3DTRANSFORMSTATETYPE t,
                                                       CONST D3DMATRIX *m) {
  return m ? d3dc_multiply_transform(CORE(This), (DWORD)t, (const float *)m)
           : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_SetViewport(IDEV *This, CONST D3DVIEWPORT9 *vp) {
  return vp ? d3dc_set_viewport(CORE(This), vp) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetViewport(IDEV *This, D3DVIEWPORT9 *vp) {
  return vp ? d3dc_get_viewport(CORE(This), vp) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_SetMaterial(IDEV *This, CONST D3DMATERIAL9 *m) {
  return m ? d3dc_set_material(CORE(This), m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetMaterial(IDEV *This, D3DMATERIAL9 *m) {
  return m ? d3dc_get_material(CORE(This), m) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_SetLight(IDEV *This, DWORD i, CONST D3DLIGHT9 *l) {
  return l ? d3dc_set_light(CORE(This), i, l) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetLight(IDEV *This, DWORD i, D3DLIGHT9 *l) {
  return l ? d3dc_get_light(CORE(This), i, l) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_LightEnable(IDEV *This, DWORD i, BOOL on) {
  return d3dc_light_enable(CORE(This), i, on);
}

static HRESULT STDMETHODCALLTYPE dev9_GetLightEnable(IDEV *This, DWORD i, BOOL *on) {
  return on ? d3dc_get_light_enable(CORE(This), i, on) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_SetClipPlane(IDEV *This, DWORD i, CONST float *p) {
  return p ? d3dc_set_clip_plane(CORE(This), i, p) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetClipPlane(IDEV *This, DWORD i, float *p) {
  return p ? d3dc_get_clip_plane(CORE(This), i, p) : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_SetRenderState(IDEV *This, D3DRENDERSTATETYPE t, DWORD v) {
  return d3dc_set_rs(CORE(This), (DWORD)t, v);
}

static HRESULT STDMETHODCALLTYPE dev9_GetRenderState(IDEV *This, D3DRENDERSTATETYPE t,
                                                    DWORD *v) {
  return v ? d3dc_get_rs(CORE(This), (DWORD)t, v) : D3DERR_INVALIDCALL;
}

/* ---- State blocks ---- */

static HRESULT STDMETHODCALLTYPE dev9_CreateStateBlock(IDEV *This, D3DSTATEBLOCKTYPE t,
                                                      IDirect3DStateBlock9 **out) {
  DWORD token;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (t < D3DSBT_ALL || t > D3DSBT_VERTEXSTATE)
    return D3DERR_INVALIDCALL;
  hr = d3dc_sb_create(CORE(This), (DWORD)t, &token);
  return FAILED(hr) ? hr : sblock_give(CORE(This), token, out);
}

static HRESULT STDMETHODCALLTYPE dev9_BeginStateBlock(IDEV *This) {
  return d3dc_sb_begin(CORE(This));
}

static HRESULT STDMETHODCALLTYPE dev9_EndStateBlock(IDEV *This, IDirect3DStateBlock9 **out) {
  DWORD token;
  HRESULT hr;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  hr = d3dc_sb_end(CORE(This), &token);
  if (FAILED(hr))
    return hr;
  DEV(This)->rec = NULL;
  return sblock_give(CORE(This), token, out);
}

static HRESULT STDMETHODCALLTYPE dev9_SetClipStatus(IDEV *This, CONST D3DCLIPSTATUS9 *cs) {
  return cs ? d3dc_set_clip_status(CORE(This), cs->ClipUnion, cs->ClipIntersection)
            : D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_GetClipStatus(IDEV *This, D3DCLIPSTATUS9 *cs) {
  return cs ? d3dc_get_clip_status(CORE(This), &cs->ClipUnion, &cs->ClipIntersection)
            : D3DERR_INVALIDCALL;
}

/* ---- Textures, stages and samplers ---- */

/* Gives the slot of a sampler number (0 to 15, D3DDMAPSAMPLER and the
 * vertex texture samplers), or -1. */
static int sampler_slot(DWORD s) {
  if (s < D3D9_PS_SAMPLERS)
    return (int)s;
  if (s >= D3DDMAPSAMPLER && s <= D3DVERTEXTEXTURESAMPLER3)
    return (int)(s - D3DDMAPSAMPLER) + D3D9_PS_SAMPLERS;
  return -1;
}

static HRESULT STDMETHODCALLTYPE dev9_GetTexture(IDEV *This, DWORD sampler,
                                                IDirect3DBaseTexture9 **out) {
  int s = sampler_slot(sampler);
  d3dc_res *t;
  if (!out || s < 0)
    return D3DERR_INVALIDCALL;
  t = s < D3DC_STAGES ? d3dc_get_texture(CORE(This), (DWORD)s) : DEV(This)->st.tex[s];
  if (t)
    d3dc_res_addref(t);
  *out = (IDirect3DBaseTexture9 *)t;
  return D3D_OK;
}

/* Sets the texture of a sampler. The core has the first D3DC_STAGES
 * samplers. */
static HRESULT STDMETHODCALLTYPE dev9_SetTexture(IDEV *This, DWORD sampler,
                                                IDirect3DBaseTexture9 *tex) {
  d3d9_device *d = DEV(This);
  int s = sampler_slot(sampler);
  d3dc_res *t = d3d9_res(tex);
  d3d9_sb *mark;
  d3d9_state *st;
  if (s < 0 || (tex && (!t || t->kind < D3DC_TEXTURE || t->kind > D3DC_CUBETEXTURE)))
    return D3DERR_INVALIDCALL;
  /* A render target with automatic mipmaps makes its levels when the
   * device reads it. */
  if (t && t->autogen && (t->usage & D3DUSAGE_RENDERTARGET))
    d3d9_gen_mips(t);
  if (s < D3DC_STAGES)
    return d3dc_set_texture(d->core, (DWORD)s, t);
  st = target(d, &mark);
  set_res(&st->tex[s], t);
  if (mark)
    mark->tex_on[s] = 1;
  return D3D_OK;
}

/* Gives 1 for a texture stage state of Direct3D 9: the sampler states
 * of Direct3D 8 moved to SetSamplerState. */
static int tss_ok(DWORD t) {
  return (t >= D3DTSS_COLOROP && t <= D3DTSS_TEXCOORDINDEX) ||
         (t >= D3DTSS_BUMPENVLSCALE && t <= D3DTSS_TEXTURETRANSFORMFLAGS) ||
         (t >= D3DTSS_COLORARG0 && t <= D3DTSS_RESULTARG) || t == D3DTSS_CONSTANT;
}

static HRESULT STDMETHODCALLTYPE dev9_GetTextureStageState(IDEV *This, DWORD stage,
                                                          D3DTEXTURESTAGESTATETYPE t,
                                                          DWORD *v) {
  if (!v || !tss_ok((DWORD)t))
    return D3DERR_INVALIDCALL;
  return d3dc_get_tss(CORE(This), stage, (DWORD)t, v);
}

static HRESULT STDMETHODCALLTYPE dev9_SetTextureStageState(IDEV *This, DWORD stage,
                                                          D3DTEXTURESTAGESTATETYPE t, DWORD v) {
  if (!tss_ok((DWORD)t))
    return D3DERR_INVALIDCALL;
  return d3dc_set_tss(CORE(This), stage, (DWORD)t, v);
}

static HRESULT STDMETHODCALLTYPE dev9_GetSamplerState(IDEV *This, DWORD sampler,
                                                     D3DSAMPLERSTATETYPE t, DWORD *v) {
  int s = sampler_slot(sampler);
  if (!v || s < 0 || t < D3DSAMP_ADDRESSU || t >= D3D9_SAMP_STATES)
    return D3DERR_INVALIDCALL;
  *v = DEV(This)->st.samp[s][t];
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetSamplerState(IDEV *This, DWORD sampler,
                                                     D3DSAMPLERSTATETYPE t, DWORD v) {
  d3d9_device *d = DEV(This);
  int s = sampler_slot(sampler);
  d3d9_sb *mark;
  d3d9_state *st;
  if (s < 0 || t < D3DSAMP_ADDRESSU || t >= D3D9_SAMP_STATES)
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  st->samp[s][t] = v;
  if (mark)
    mark->samp_on[s][t] = 1;
  if (s < D3DC_STAGES && samp_tss[t])
    d3dc_set_tss(d->core, (DWORD)s, samp_tss[t], v);
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_ValidateDevice(IDEV *This, DWORD *passes) {
  return d3dc_validate(CORE(This), passes);
}

static HRESULT STDMETHODCALLTYPE dev9_SetPaletteEntries(IDEV *This, UINT n,
                                                       CONST PALETTEENTRY *e) {
  return d3dc_set_palette(CORE(This), n, e);
}

static HRESULT STDMETHODCALLTYPE dev9_GetPaletteEntries(IDEV *This, UINT n, PALETTEENTRY *e) {
  return d3dc_get_palette(CORE(This), n, e);
}

static HRESULT STDMETHODCALLTYPE dev9_SetCurrentTexturePalette(IDEV *This, UINT n) {
  return d3dc_set_current_palette(CORE(This), n);
}

static HRESULT STDMETHODCALLTYPE dev9_GetCurrentTexturePalette(IDEV *This, UINT *n) {
  return d3dc_get_current_palette(CORE(This), n);
}

static HRESULT STDMETHODCALLTYPE dev9_SetScissorRect(IDEV *This, CONST RECT *r) {
  d3d9_device *d = DEV(This);
  d3d9_sb *mark;
  d3d9_state *st;
  if (!r || r->left > r->right || r->top > r->bottom)
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  st->scissor = *r;
  if (mark) {
    mark->scissor_on = 1;
    return D3D_OK;
  }
  return d3dc_set_scissor(d->core, r);
}

static HRESULT STDMETHODCALLTYPE dev9_GetScissorRect(IDEV *This, RECT *r) {
  if (!r)
    return D3DERR_INVALIDCALL;
  *r = DEV(This)->st.scissor;
  return D3D_OK;
}

/* softgfx transforms the vertices in software for each type of vertex
 * processing. */
static HRESULT STDMETHODCALLTYPE dev9_SetSoftwareVertexProcessing(IDEV *This, BOOL sw) {
  DEV(This)->sw_vp = sw;
  return D3D_OK;
}

static BOOL STDMETHODCALLTYPE dev9_GetSoftwareVertexProcessing(IDEV *This) {
  return DEV(This)->sw_vp;
}

/* softgfx has no tessellator: it keeps the value only. */
static HRESULT STDMETHODCALLTYPE dev9_SetNPatchMode(IDEV *This, float segs) {
  DEV(This)->npatch = segs;
  return D3D_OK;
}

static float STDMETHODCALLTYPE dev9_GetNPatchMode(IDEV *This) {
  return DEV(This)->npatch;
}

/* ---- Draws ---- */

static HRESULT STDMETHODCALLTYPE dev9_DrawPrimitive(IDEV *This, D3DPRIMITIVETYPE pt, UINT start,
                                                   UINT prims) {
  return draw(DEV(This), pt, start, d3dc_prim_verts((int)pt, prims), NULL, 0, 0, NULL, 0);
}

/* Gives the bytes of an index of the format f, or 0. */
static int index_size(D3DFORMAT f) {
  return f == D3DFMT_INDEX16 ? 2 : (f == D3DFMT_INDEX32 ? 4 : 0);
}

/* Draws with the index buffer. The indices count from the base vertex
 * index. For a negative base, softgfx adds the base to a copy of the
 * indices. */
static HRESULT STDMETHODCALLTYPE dev9_DrawIndexedPrimitive(IDEV *This, D3DPRIMITIVETYPE pt,
                                                          INT base, UINT min_index, UINT nverts,
                                                          UINT start, UINT prims) {
  d3d9_device *d = DEV(This);
  d3dc_res *ib = d->st.ib;
  UINT n = d3dc_prim_verts((int)pt, prims), i;
  const BYTE *idx;
  uint32_t *copy;
  int isize;
  HRESULT hr;
  if (!ib || !n)
    return D3DERR_INVALIDCALL;
  isize = index_size((D3DFORMAT)ib->format);
  if (((UINT64)start + n) * (UINT)isize > ib->size)
    return D3DERR_INVALIDCALL;
  idx = ib->data + (size_t)start * isize;
  if (base >= 0)
    return draw(d, pt, (UINT)base, min_index + nverts, idx, isize, n, NULL, 0);
  copy = (uint32_t *)malloc(n * sizeof(*copy));
  if (!copy)
    return E_OUTOFMEMORY;
  for (i = 0; i < n; i++) {
    long v = isize == 2 ? (long)((const uint16_t *)(const void *)idx)[i]
                        : (long)((const uint32_t *)(const void *)idx)[i];
    copy[i] = v + base < 0 ? 0 : (uint32_t)(v + base);
  }
  hr = (long)min_index + base < 0 ? D3DERR_INVALIDCALL
                                  : draw(d, pt, 0, (UINT)((long)min_index + base) + nverts, copy,
                                         4, n, NULL, 0);
  free(copy);
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_DrawPrimitiveUP(IDEV *This, D3DPRIMITIVETYPE pt,
                                                     UINT prims, CONST void *data, UINT stride) {
  d3d9_device *d = DEV(This);
  HRESULT hr;
  if (!data || !stride)
    return D3DERR_INVALIDCALL;
  hr = draw(d, pt, 0, d3dc_prim_verts((int)pt, prims), NULL, 0, 0, data, stride);
  up_done(d);
  return hr;
}

static HRESULT STDMETHODCALLTYPE dev9_DrawIndexedPrimitiveUP(IDEV *This, D3DPRIMITIVETYPE pt,
                                                            UINT min_index, UINT nverts,
                                                            UINT prims, CONST void *idx,
                                                            D3DFORMAT fmt, CONST void *data,
                                                            UINT stride) {
  d3d9_device *d = DEV(This);
  int isize = index_size(fmt);
  UINT n = d3dc_prim_verts((int)pt, prims);
  HRESULT hr;
  if (!idx || !data || !stride || !isize || !n)
    return D3DERR_INVALIDCALL;
  hr = draw(d, pt, 0, min_index + nverts, idx, isize, n, data, stride);
  up_done(d);
  return hr;
}

/* Transforms and lights vertices with the fixed function pipeline. The
 * declaration of the output is the FVF code of the buffer. */
static HRESULT STDMETHODCALLTYPE dev9_ProcessVertices(IDEV *This, UINT first, UINT dst_first,
                                                     UINT count, IDirect3DVertexBuffer9 *dst,
                                                     IDirect3DVertexDeclaration9 *decl,
                                                     DWORD flags) {
  d3d9_device *d = DEV(This);
  d3dc_elem e[D3DC_MAX_ELEMS];
  d3dc_res *b = d3d9_res(dst);
  int ne;
  (void)decl;
  if (!b || !count)
    return D3DERR_INVALIDCALL;
  /* The values start at vertex 0; the core reads from vertex first. */
  ne = make_elems(d, 0, first + count, NULL, 0, 0, 0, e);
  if (ne < 0)
    return D3DERR_INVALIDCALL;
  return d3dc_process_vertices(d->core, e, ne, first, count, b, dst_first, flags);
}

/* ---- Vertex declarations and FVF codes ---- */

static HRESULT STDMETHODCALLTYPE dev9_CreateVertexDeclaration(IDEV *This,
                                                             CONST D3DVERTEXELEMENT9 *e,
                                                             IDirect3DVertexDeclaration9 **out) {
  d3d9_decl *dc;
  UINT n = 0;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (!e)
    return D3DERR_INVALIDCALL;
  while (n <= MAXD3DDECLLENGTH && e[n].Stream != 0xFF)
    n++;
  dc = decl_create(CORE(This), e, n, 0);
  if (!dc)
    return D3DERR_INVALIDCALL;
  *out = (IDirect3DVertexDeclaration9 *)(void *)dc;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetVertexDeclaration(IDEV *This,
                                                          IDirect3DVertexDeclaration9 *decl) {
  d3d9_device *d = DEV(This);
  d3d9_decl *dc = (d3d9_decl *)(void *)decl;
  d3d9_sb *mark;
  d3d9_state *st;
  if (dc && dc->c.lpVtbl != &decl9_vtbl)
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  BIND(st->decl, dc);
  st->fvf = dc ? dc->fvf : 0;
  if (mark)
    mark->decl_on = 1;
  return D3D_OK;
}

/* Gives the declaration, which a declaration of the FVF code replaces
 * after SetFVF. */
static HRESULT STDMETHODCALLTYPE dev9_GetVertexDeclaration(IDEV *This,
                                                          IDirect3DVertexDeclaration9 **out) {
  d3d9_state *st = &DEV(This)->st;
  d3d9_decl *dc;
  if (!out)
    return D3DERR_INVALIDCALL;
  *out = NULL;
  if (st->decl) {
    give_child(&st->decl->c);
    *out = (IDirect3DVertexDeclaration9 *)(void *)st->decl;
    return D3D_OK;
  }
  if (!st->fvf)
    return D3D_OK;
  /* The new declaration has the layout of the FVF code. The program
   * gets its first reference. */
  dc = decl_from_fvf(CORE(This), st->fvf);
  if (!dc)
    return E_OUTOFMEMORY;
  BIND(st->decl, dc);
  *out = (IDirect3DVertexDeclaration9 *)(void *)dc;
  return D3D_OK;
}

/* Sets an FVF code: the draws read stream 0 in the layout of the code. */
static HRESULT STDMETHODCALLTYPE dev9_SetFVF(IDEV *This, DWORD fvf) {
  d3d9_device *d = DEV(This);
  d3d9_sb *mark;
  d3d9_state *st;
  if (fvf && !d3dc_fvf_size(fvf))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  BIND(st->decl, NULL);
  st->fvf = fvf;
  if (mark)
    mark->decl_on = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetFVF(IDEV *This, DWORD *fvf) {
  if (!fvf)
    return D3DERR_INVALIDCALL;
  *fvf = DEV(This)->st.fvf;
  return D3D_OK;
}

/* ---- Shaders and constants ---- */

/* Binds a shader (pixel 1: the pixel shader). */
static HRESULT set_shader(d3d9_device *d, void *p, int pixel) {
  d3d9_shader *s = (d3d9_shader *)p;
  d3d9_sb *mark;
  d3d9_state *st;
  if (s && s->c.lpVtbl != (pixel ? (const void *)&ps9_vtbl : (const void *)&vs9_vtbl))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  if (pixel) {
    BIND(st->ps, s);
    if (mark)
      mark->ps_on = 1;
  } else {
    BIND(st->vs, s);
    if (mark)
      mark->vs_on = 1;
  }
  return D3D_OK;
}

/* Gives a bound shader with a reference, or NULL. */
static HRESULT get_shader(d3d9_shader *s, void **out) {
  if (!out)
    return D3DERR_INVALIDCALL;
  if (s)
    give_child(&s->c);
  *out = s;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateVertexShader(IDEV *This, CONST DWORD *func,
                                                        IDirect3DVertexShader9 **out) {
  return shader_create(This, func, 0, (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_SetVertexShader(IDEV *This, IDirect3DVertexShader9 *s) {
  return set_shader(DEV(This), s, 0);
}

static HRESULT STDMETHODCALLTYPE dev9_GetVertexShader(IDEV *This, IDirect3DVertexShader9 **out) {
  return get_shader(DEV(This)->st.vs, (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_CreatePixelShader(IDEV *This, CONST DWORD *func,
                                                       IDirect3DPixelShader9 **out) {
  return shader_create(This, func, 1, (void **)out);
}

static HRESULT STDMETHODCALLTYPE dev9_SetPixelShader(IDEV *This, IDirect3DPixelShader9 *s) {
  return set_shader(DEV(This), s, 1);
}

static HRESULT STDMETHODCALLTYPE dev9_GetPixelShader(IDEV *This, IDirect3DPixelShader9 **out) {
  return get_shader(DEV(This)->st.ps, (void **)out);
}

/* Sets count registers of the constants of kind k from register reg. */
static HRESULT set_consts(IDEV *This, int k, UINT reg, const void *data, UINT count) {
  d3d9_sb *mark;
  d3d9_state *st;
  if (!data || reg >= consts[k].count || count > consts[k].count - reg)
    return D3DERR_INVALIDCALL;
  st = target(DEV(This), &mark);
  memcpy(const_at(st, k, reg), data, (size_t)count * consts[k].size);
  if (mark)
    memset((BYTE *)mark + consts[k].mark + reg, 1, count);
  return D3D_OK;
}

/* Gives count registers of the constants of kind k from register reg. */
static HRESULT get_consts(IDEV *This, int k, UINT reg, void *data, UINT count) {
  if (!data || reg >= consts[k].count || count > consts[k].count - reg)
    return D3DERR_INVALIDCALL;
  memcpy(data, const_at(&DEV(This)->st, k, reg), (size_t)count * consts[k].size);
  return D3D_OK;
}

/* Makes the set and get methods of the constants of kind K with the
 * suffix S and the type T. */
#define CONST_METHODS(S, K, T)                                                                     \
  static HRESULT STDMETHODCALLTYPE dev9_Set##S(IDEV *This, UINT reg, CONST T *data, UINT count) {  \
    return set_consts(This, K, reg, data, count);                                                  \
  }                                                                                                \
  static HRESULT STDMETHODCALLTYPE dev9_Get##S(IDEV *This, UINT reg, T *data, UINT count) {        \
    return get_consts(This, K, reg, data, count);                                                  \
  }

CONST_METHODS(VertexShaderConstantF, K_VSF, float)
CONST_METHODS(VertexShaderConstantI, K_VSI, int)
CONST_METHODS(VertexShaderConstantB, K_VSB, BOOL)
CONST_METHODS(PixelShaderConstantF, K_PSF, float)
CONST_METHODS(PixelShaderConstantI, K_PSI, int)
CONST_METHODS(PixelShaderConstantB, K_PSB, BOOL)

/* ---- Streams and indices ---- */

static HRESULT STDMETHODCALLTYPE dev9_SetStreamSource(IDEV *This, UINT n,
                                                     IDirect3DVertexBuffer9 *vb, UINT off,
                                                     UINT stride) {
  d3d9_device *d = DEV(This);
  d3d9_sb *mark;
  d3d9_state *st;
  d3dc_res *b = d3d9_res(vb);
  if (n >= D3DC_STREAMS || (vb && (!b || b->kind != D3DC_VERTEXBUFFER)) || (off & 3))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  set_res(&st->streams[n].vb, b);
  st->streams[n].offset = off;
  st->streams[n].stride = stride;
  if (mark)
    mark->stream_on[n] = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetStreamSource(IDEV *This, UINT n,
                                                     IDirect3DVertexBuffer9 **vb, UINT *off,
                                                     UINT *stride) {
  d3d9_stream *s;
  if (n >= D3DC_STREAMS || !vb || !off || !stride)
    return D3DERR_INVALIDCALL;
  s = &DEV(This)->st.streams[n];
  if (s->vb)
    d3dc_res_addref(s->vb);
  *vb = (IDirect3DVertexBuffer9 *)s->vb;
  *off = s->offset;
  *stride = s->stride;
  return D3D_OK;
}

/* Sets the frequency of a stream: the number of instances (stream 0,
 * D3DSTREAMSOURCE_INDEXEDDATA) or the instances of each value
 * (D3DSTREAMSOURCE_INSTANCEDATA). */
static HRESULT STDMETHODCALLTYPE dev9_SetStreamSourceFreq(IDEV *This, UINT n, UINT v) {
  d3d9_device *d = DEV(This);
  d3d9_sb *mark;
  d3d9_state *st;
  UINT kind = v & (D3DSTREAMSOURCE_INDEXEDDATA | D3DSTREAMSOURCE_INSTANCEDATA);
  if (n >= D3DC_STREAMS || kind == (D3DSTREAMSOURCE_INDEXEDDATA | D3DSTREAMSOURCE_INSTANCEDATA) ||
      (kind == D3DSTREAMSOURCE_INSTANCEDATA && n == 0) || !(v & 0x3FFFFFFF))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  st->streams[n].freq = v;
  if (mark)
    mark->stream_on[n] = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetStreamSourceFreq(IDEV *This, UINT n, UINT *v) {
  if (n >= D3DC_STREAMS || !v)
    return D3DERR_INVALIDCALL;
  *v = DEV(This)->st.streams[n].freq;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetIndices(IDEV *This, IDirect3DIndexBuffer9 *ib) {
  d3d9_device *d = DEV(This);
  d3d9_sb *mark;
  d3d9_state *st;
  d3dc_res *b = d3d9_res(ib);
  if (ib && (!b || b->kind != D3DC_INDEXBUFFER))
    return D3DERR_INVALIDCALL;
  st = target(d, &mark);
  set_res(&st->ib, b);
  if (mark)
    mark->ib_on = 1;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetIndices(IDEV *This, IDirect3DIndexBuffer9 **ib) {
  d3d9_device *d = DEV(This);
  if (!ib)
    return D3DERR_INVALIDCALL;
  if (d->st.ib)
    d3dc_res_addref(d->st.ib);
  *ib = (IDirect3DIndexBuffer9 *)d->st.ib;
  return D3D_OK;
}

/* ---- Patches: softgfx has no tessellator (the capabilities give no
 * patch support). ---- */

static HRESULT STDMETHODCALLTYPE dev9_DrawRectPatch(IDEV *This, UINT h, CONST float *segs,
                                                   CONST D3DRECTPATCH_INFO *info) {
  (void)This;
  (void)h;
  (void)segs;
  (void)info;
  return D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_DrawTriPatch(IDEV *This, UINT h, CONST float *segs,
                                                  CONST D3DTRIPATCH_INFO *info) {
  (void)This;
  (void)h;
  (void)segs;
  (void)info;
  return D3DERR_INVALIDCALL;
}

static HRESULT STDMETHODCALLTYPE dev9_DeletePatch(IDEV *This, UINT h) {
  (void)This;
  (void)h;
  return D3DERR_INVALIDCALL;
}

/* Makes a query. A NULL out tells if softgfx has the type. */
static HRESULT STDMETHODCALLTYPE dev9_CreateQuery(IDEV *This, D3DQUERYTYPE t,
                                                 IDirect3DQuery9 **out) {
  d3d9_query *q;
  if (!query_size(t))
    return D3DERR_NOTAVAILABLE;
  if (!out)
    return D3D_OK;
  *out = NULL;
  q = (d3d9_query *)calloc(1, sizeof(*q));
  if (!q)
    return E_OUTOFMEMORY;
  q->type = t;
  if (t == D3DQUERYTYPE_OCCLUSION) {
    q->gl = d3dc_query_create(CORE(This));
    if (!q->gl) {
      free(q);
      return D3DERR_NOTAVAILABLE;
    }
  }
  child_init(&q->c, &q9_vtbl, CORE(This), query_destroy);
  *out = (IDirect3DQuery9 *)(void *)q;
  return D3D_OK;
}

/* ---- IDirect3DDevice9Ex ---- */

/* softgfx has no convolution filter: it accepts the kernel only. */
static HRESULT STDMETHODCALLTYPE dev9_SetConvolutionMonoKernel(IDEV *This, UINT w, UINT h,
                                                              float *rows, float *cols) {
  (void)This;
  (void)rows;
  (void)cols;
  return w && h ? D3D_OK : D3DERR_INVALIDCALL;
}

/* softgfx does not have ComposeRects (a monochrome text operation). */
static HRESULT STDMETHODCALLTYPE dev9_ComposeRects(IDEV *This, IDirect3DSurface9 *src,
                                                  IDirect3DSurface9 *dst,
                                                  IDirect3DVertexBuffer9 *srcd, UINT n,
                                                  IDirect3DVertexBuffer9 *dstd,
                                                  D3DCOMPOSERECTSOP op, int x, int y) {
  (void)This;
  (void)src;
  (void)dst;
  (void)srcd;
  (void)n;
  (void)dstd;
  (void)op;
  (void)x;
  (void)y;
  return D3DERR_NOTAVAILABLE;
}

static HRESULT STDMETHODCALLTYPE dev9_PresentEx(IDEV *This, CONST RECT *src, CONST RECT *dst,
                                               HWND hwnd, CONST RGNDATA *dirty, DWORD flags) {
  (void)flags;
  return dev9_Present(This, src, dst, hwnd, dirty);
}

static HRESULT STDMETHODCALLTYPE dev9_GetGPUThreadPriority(IDEV *This, INT *p) {
  if (!p)
    return D3DERR_INVALIDCALL;
  *p = DEV(This)->gpu_priority;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetGPUThreadPriority(IDEV *This, INT p) {
  if (p < -7 || p > 7)
    return D3DERR_INVALIDCALL;
  DEV(This)->gpu_priority = p;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_WaitForVBlank(IDEV *This, UINT swap) {
  (void)This;
  return swap ? D3DERR_INVALIDCALL : D3D_OK;
}

/* softgfx keeps all the resources in system memory. */
static HRESULT STDMETHODCALLTYPE dev9_CheckResourceResidency(IDEV *This, IDirect3DResource9 **r,
                                                            UINT32 n) {
  (void)This;
  return n && !r ? D3DERR_INVALIDCALL : D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_SetMaximumFrameLatency(IDEV *This, UINT n) {
  if (n > 20)
    return D3DERR_INVALIDCALL;
  DEV(This)->max_latency = n;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_GetMaximumFrameLatency(IDEV *This, UINT *n) {
  if (!n)
    return D3DERR_INVALIDCALL;
  *n = DEV(This)->max_latency ? DEV(This)->max_latency : 3;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_CheckDeviceState(IDEV *This, HWND hwnd) {
  (void)This;
  (void)hwnd;
  return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE dev9_CreateRenderTargetEx(IDEV *This, UINT w, UINT h,
                                                          D3DFORMAT fmt, D3DMULTISAMPLE_TYPE ms,
                                                          DWORD quality, BOOL lockable,
                                                          IDirect3DSurface9 **out,
                                                          HANDLE *shared, DWORD usage) {
  (void)usage;
  return dev9_CreateRenderTarget(This, w, h, fmt, ms, quality, lockable, out, shared);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateOffscreenPlainSurfaceEx(IDEV *This, UINT w, UINT h,
                                                                   D3DFORMAT fmt, D3DPOOL pool,
                                                                   IDirect3DSurface9 **out,
                                                                   HANDLE *shared,
                                                                   DWORD usage) {
  (void)usage;
  return dev9_CreateOffscreenPlainSurface(This, w, h, fmt, pool, out, shared);
}

static HRESULT STDMETHODCALLTYPE dev9_CreateDepthStencilSurfaceEx(
    IDEV *This, UINT w, UINT h, D3DFORMAT fmt, D3DMULTISAMPLE_TYPE ms, DWORD quality,
    BOOL discard, IDirect3DSurface9 **out, HANDLE *shared, DWORD usage) {
  (void)usage;
  return dev9_CreateDepthStencilSurface(This, w, h, fmt, ms, quality, discard, out, shared);
}

static HRESULT STDMETHODCALLTYPE dev9_ResetEx(IDEV *This, D3DPRESENT_PARAMETERS *pp,
                                             D3DDISPLAYMODEEX *mode) {
  if (pp && ((!pp->Windowed && !mode) || (pp->Windowed && mode)))
    return D3DERR_INVALIDCALL;
  return dev9_Reset(This, pp);
}

static HRESULT STDMETHODCALLTYPE dev9_GetDisplayModeEx(IDEV *This, UINT swap,
                                                      D3DDISPLAYMODEEX *m,
                                                      D3DDISPLAYROTATION *rot) {
  (void)This;
  if (swap || (m && m->Size < sizeof(*m)))
    return D3DERR_INVALIDCALL;
  d3d9_mode_ex(m, rot);
  return D3D_OK;
}

static const IDirect3DDevice9ExVtbl dev9_vtbl = {
    dev9_QueryInterface,
    dev9_AddRef,
    dev9_Release,
    dev9_TestCooperativeLevel,
    dev9_GetAvailableTextureMem,
    dev9_EvictManagedResources,
    dev9_GetDirect3D,
    dev9_GetDeviceCaps,
    dev9_GetDisplayMode,
    dev9_GetCreationParameters,
    dev9_SetCursorProperties,
    dev9_SetCursorPosition,
    dev9_ShowCursor,
    dev9_CreateAdditionalSwapChain,
    dev9_GetSwapChain,
    dev9_GetNumberOfSwapChains,
    dev9_Reset,
    dev9_Present,
    dev9_GetBackBuffer,
    dev9_GetRasterStatus,
    dev9_SetDialogBoxMode,
    dev9_SetGammaRamp,
    dev9_GetGammaRamp,
    dev9_CreateTexture,
    dev9_CreateVolumeTexture,
    dev9_CreateCubeTexture,
    dev9_CreateVertexBuffer,
    dev9_CreateIndexBuffer,
    dev9_CreateRenderTarget,
    dev9_CreateDepthStencilSurface,
    dev9_UpdateSurface,
    dev9_UpdateTexture,
    dev9_GetRenderTargetData,
    dev9_GetFrontBufferData,
    dev9_StretchRect,
    dev9_ColorFill,
    dev9_CreateOffscreenPlainSurface,
    dev9_SetRenderTarget,
    dev9_GetRenderTarget,
    dev9_SetDepthStencilSurface,
    dev9_GetDepthStencilSurface,
    dev9_BeginScene,
    dev9_EndScene,
    dev9_Clear,
    dev9_SetTransform,
    dev9_GetTransform,
    dev9_MultiplyTransform,
    dev9_SetViewport,
    dev9_GetViewport,
    dev9_SetMaterial,
    dev9_GetMaterial,
    dev9_SetLight,
    dev9_GetLight,
    dev9_LightEnable,
    dev9_GetLightEnable,
    dev9_SetClipPlane,
    dev9_GetClipPlane,
    dev9_SetRenderState,
    dev9_GetRenderState,
    dev9_CreateStateBlock,
    dev9_BeginStateBlock,
    dev9_EndStateBlock,
    dev9_SetClipStatus,
    dev9_GetClipStatus,
    dev9_GetTexture,
    dev9_SetTexture,
    dev9_GetTextureStageState,
    dev9_SetTextureStageState,
    dev9_GetSamplerState,
    dev9_SetSamplerState,
    dev9_ValidateDevice,
    dev9_SetPaletteEntries,
    dev9_GetPaletteEntries,
    dev9_SetCurrentTexturePalette,
    dev9_GetCurrentTexturePalette,
    dev9_SetScissorRect,
    dev9_GetScissorRect,
    dev9_SetSoftwareVertexProcessing,
    dev9_GetSoftwareVertexProcessing,
    dev9_SetNPatchMode,
    dev9_GetNPatchMode,
    dev9_DrawPrimitive,
    dev9_DrawIndexedPrimitive,
    dev9_DrawPrimitiveUP,
    dev9_DrawIndexedPrimitiveUP,
    dev9_ProcessVertices,
    dev9_CreateVertexDeclaration,
    dev9_SetVertexDeclaration,
    dev9_GetVertexDeclaration,
    dev9_SetFVF,
    dev9_GetFVF,
    dev9_CreateVertexShader,
    dev9_SetVertexShader,
    dev9_GetVertexShader,
    dev9_SetVertexShaderConstantF,
    dev9_GetVertexShaderConstantF,
    dev9_SetVertexShaderConstantI,
    dev9_GetVertexShaderConstantI,
    dev9_SetVertexShaderConstantB,
    dev9_GetVertexShaderConstantB,
    dev9_SetStreamSource,
    dev9_GetStreamSource,
    dev9_SetStreamSourceFreq,
    dev9_GetStreamSourceFreq,
    dev9_SetIndices,
    dev9_GetIndices,
    dev9_CreatePixelShader,
    dev9_SetPixelShader,
    dev9_GetPixelShader,
    dev9_SetPixelShaderConstantF,
    dev9_GetPixelShaderConstantF,
    dev9_SetPixelShaderConstantI,
    dev9_GetPixelShaderConstantI,
    dev9_SetPixelShaderConstantB,
    dev9_GetPixelShaderConstantB,
    dev9_DrawRectPatch,
    dev9_DrawTriPatch,
    dev9_DeletePatch,
    dev9_CreateQuery,
    dev9_SetConvolutionMonoKernel,
    dev9_ComposeRects,
    dev9_PresentEx,
    dev9_GetGPUThreadPriority,
    dev9_SetGPUThreadPriority,
    dev9_WaitForVBlank,
    dev9_CheckResourceResidency,
    dev9_SetMaximumFrameLatency,
    dev9_GetMaximumFrameLatency,
    dev9_CheckDeviceState,
    dev9_CreateRenderTargetEx,
    dev9_CreateOffscreenPlainSurfaceEx,
    dev9_CreateDepthStencilSurfaceEx,
    dev9_ResetEx,
    dev9_GetDisplayModeEx};

/* Makes a device for the Direct3D 9 object d3d (ex 1: CreateDeviceEx). */
HRESULT d3d9_device_create(IDirect3D9Ex *d3d, D3DDEVTYPE type, HWND focus, DWORD flags,
                           D3DPRESENT_PARAMETERS *pp, int ex, IDirect3DDevice9Ex **out) {
  d3d9_device *d;
  d3dc_present p;
  HRESULT hr;
  DWORD vp = flags & (D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_HARDWARE_VERTEXPROCESSING |
                      D3DCREATE_MIXED_VERTEXPROCESSING);
  /* The flags must give one type of vertex processing. */
  if (!vp || (vp & (vp - 1)) || !d3d9_present_params(&p, pp, ex))
    return D3DERR_INVALIDCALL;
  d = (d3d9_device *)calloc(1, sizeof(*d));
  if (!d)
    return E_OUTOFMEMORY;
  d->lpVtbl = &dev9_vtbl;
  d->d3d = d3d;
  d->ex = ex;
  d->cp.AdapterOrdinal = 0;
  d->cp.DeviceType = type;
  d->cp.hFocusWindow = focus;
  d->cp.BehaviorFlags = flags;
  d->sw_vp = vp == D3DCREATE_SOFTWARE_VERTEXPROCESSING;
  init_state(&d->st);
  hr = d3dc_device_create(d, dev9_free, &d3d9_vtbls, focus, &p, &d->core);
  if (FAILED(hr)) {
    free(d);
    return hr;
  }
  IDirect3D9Ex_AddRef(d3d);
  d3dc_device_sb_ext(d->core, &sb_ext, d);
  d3dc_get_scissor(d->core, &d->st.scissor);
  d3d9_give_params(d3dc_device_swap(d->core), pp);
  *out = (IDirect3DDevice9Ex *)d;
  return D3D_OK;
}

D3D9_METHODS_END
