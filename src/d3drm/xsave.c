/* xsave.c - the Save methods of Direct3D retained mode: mesh builders
 * and frames to DirectX files (.x), in the text format or in the binary
 * format.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>

#include "d3drm_int.h"

/* The token numbers of the binary format. */
enum {
  B_NAME = 1,
  B_STRING = 2,
  B_INTEGER_LIST = 6,
  B_FLOAT_LIST = 7,
  B_OBRACE = 10,
  B_CBRACE = 11,
  B_SEMICOLON = 20
};

/* The maximum depth of frames in a file. */
#define MAX_FRAMES 64

/* A writer of a DirectX file. It makes the file in memory. */
typedef struct xw {
  rm_buf buf;
  int bin;
  int err;
  int list;       /* binary: the kind of the numbers in pend */
  uint32_t *pend; /* binary: the numbers that are not written yet */
  unsigned npend, cappend;
} xw;

/* Writes bytes. */
static void put(xw *w, const void *d, size_t n) {
  if (n && rm_buf_add(&w->buf, d, n))
    w->err = 1;
}

/* Writes a little-endian value of n bytes. */
static void put_le(xw *w, unsigned long v, int n) {
  unsigned char b[4];
  int i;
  for (i = 0; i < n; i++)
    b[i] = (unsigned char)(v >> (8 * i));
  put(w, b, (size_t)n);
}

/* Binary: writes the list of numbers that is not written yet. */
static void flush(xw *w) {
  unsigned i;
  if (!w->bin || !w->npend)
    return;
  put_le(w, (unsigned long)w->list, 2);
  put_le(w, w->npend, 4);
  for (i = 0; i < w->npend; i++)
    put_le(w, w->pend[i], 4);
  w->npend = 0;
}

/* Binary: adds a number of a kind to the list. */
static void push(xw *w, int list, uint32_t v) {
  if (w->list != list)
    flush(w);
  w->list = list;
  if (w->npend == w->cappend) {
    unsigned cap = w->cappend ? w->cappend * 2 : 256;
    uint32_t *p = (uint32_t *)realloc(w->pend, cap * sizeof(*p));
    if (!p) {
      w->err = 1;
      return;
    }
    w->pend = p;
    w->cappend = cap;
  }
  w->pend[w->npend++] = v;
}

/* Writes text. The binary format has no text. */
static void w_text(xw *w, const char *s) {
  if (!w->bin)
    put(w, s, strlen(s));
}

/* Writes an integer and, in the text format, the separator sep. */
static void w_int(xw *w, unsigned long v, const char *sep) {
  char b[32];
  if (w->bin) {
    push(w, B_INTEGER_LIST, (uint32_t)v);
    return;
  }
  sprintf(b, "%lu", v);
  w_text(w, b);
  w_text(w, sep);
}

/* Writes a float and, in the text format, the separator sep. */
static void w_float(xw *w, double v, const char *sep) {
  char b[48];
  if (w->bin) {
    float f = (float)v;
    uint32_t u;
    memcpy(&u, &f, 4);
    push(w, B_FLOAT_LIST, u);
    return;
  }
  sprintf(b, "%f", v);
  w_text(w, b);
  w_text(w, sep);
}

/* Writes a binary name token. */
static void bin_name(xw *w, int tok, const char *s) {
  size_t n = strlen(s);
  put_le(w, (unsigned long)tok, 2);
  put_le(w, (unsigned long)n, 4);
  put(w, s, n);
}

/* Writes a string and, in the text format, the separator sep. */
static void w_string(xw *w, const char *s, const char *sep) {
  if (w->bin) {
    flush(w);
    bin_name(w, B_STRING, s);
    put_le(w, B_SEMICOLON, 2);
    return;
  }
  w_text(w, "\"");
  w_text(w, s);
  w_text(w, "\"");
  w_text(w, sep);
}

/* Changes an object name to a name that the text format accepts. */
static void clean_name(const char *in, char *out, size_t size) {
  size_t k = 0;
  if (*in && ((*in >= '0' && *in <= '9') || *in == '-' || *in == '.'))
    out[k++] = '_';
  for (; *in && k + 1 < size; in++) {
    char c = *in;
    int ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
             c == '_' || c == '-' || c == '.';
    out[k++] = ok ? c : '_';
  }
  out[k] = 0;
}

/* Starts a data object of a template, with an object name or NULL. */
static void w_begin(xw *w, const char *type, const char *name) {
  char n[256];
  if (name && *name)
    clean_name(name, n, sizeof(n));
  else
    n[0] = 0;
  if (w->bin) {
    flush(w);
    bin_name(w, B_NAME, type);
    if (n[0])
      bin_name(w, B_NAME, n);
    put_le(w, B_OBRACE, 2);
    return;
  }
  w_text(w, type);
  if (n[0]) {
    w_text(w, " ");
    w_text(w, n);
  }
  w_text(w, " {\n");
}

/* Ends a data object. */
static void w_end(xw *w) {
  if (w->bin) {
    flush(w);
    put_le(w, B_CBRACE, 2);
    return;
  }
  w_text(w, "}\n");
}

/* Writes the separator after element i of an array of n elements. */
static void w_next(xw *w, unsigned long i, unsigned long n) {
  w_text(w, i + 1 < n ? ",\n" : ";\n");
}

/* Writes a color: three or four floats. */
static void w_color(xw *w, D3DVALUE r, D3DVALUE g, D3DVALUE b, const D3DVALUE *a) {
  w_float(w, r, ";");
  w_float(w, g, ";");
  w_float(w, b, ";");
  if (a)
    w_float(w, *a, ";");
  w_text(w, ";\n");
}

/* A material of a mesh: a face color, a material and a texture. */
typedef struct xmat {
  D3DCOLOR color;
  rm_mat *mat;
  rm_tex *tex;
} xmat;

/* Writes a Material data object. */
static void save_material(xw *w, const xmat *m, D3DRMSAVEOPTIONS opt) {
  D3DVALUE a = D3DRMColorGetAlpha(m->color);
  w_begin(w, "Material", m->mat ? m->mat->hdr.name : NULL);
  w_color(w, D3DRMColorGetRed(m->color), D3DRMColorGetGreen(m->color),
          D3DRMColorGetBlue(m->color), &a);
  w_float(w, m->mat ? m->mat->power : 0.0f, ";\n");
  if (m->mat) {
    w_color(w, m->mat->spec[0], m->mat->spec[1], m->mat->spec[2], NULL);
    w_color(w, m->mat->emis[0], m->mat->emis[1], m->mat->emis[2], NULL);
  } else {
    w_color(w, 0.0f, 0.0f, 0.0f, NULL);
    w_color(w, 0.0f, 0.0f, 0.0f, NULL);
  }
  if (m->tex && m->tex->hdr.name && (opt & D3DRMXOFSAVE_TEXTURENAMES)) {
    w_begin(w, "TextureFilename", NULL);
    w_string(w, m->tex->hdr.name, ";\n");
    w_end(w);
  }
  w_end(w);
}

/* Writes the faces of a mesh builder, with the vertex indices or with
 * the normal indices (ni gives the normal index of each face vertex). */
static void save_faces(xw *w, rm_mb *mb, const int *ni) {
  int f, k = 0;
  w_int(w, (unsigned long)mb->faces.n, ";\n");
  for (f = 0; f < mb->faces.n; f++) {
    rm_face *face = (rm_face *)mb->faces.v[f];
    int i;
    w_int(w, (unsigned long)face->n, ";");
    for (i = 0; i < face->n; i++)
      w_int(w, (unsigned long)(ni ? ni[k++] : face->vi[i]), i + 1 < face->n ? "," : ";");
    if (face->n == 0)
      w_text(w, ";");
    w_next(w, (unsigned long)f, (unsigned long)mb->faces.n);
  }
}

/* Writes the MeshNormals data object of a mesh builder. A face vertex
 * without a normal gets the normal of its face. */
static int save_normals(xw *w, rm_mb *mb) {
  int nfv = 0, extra = 0, f, k = 0, i, nn;
  int *ni;
  D3DVECTOR *fn;
  for (f = 0; f < mb->faces.n; f++)
    nfv += ((rm_face *)mb->faces.v[f])->n;
  ni = (int *)malloc(((size_t)nfv + 1) * sizeof(int));
  fn = (D3DVECTOR *)malloc(((size_t)mb->faces.n + 1) * sizeof(D3DVECTOR));
  if (!ni || !fn) {
    free(ni);
    free(fn);
    return -1;
  }
  for (f = 0; f < mb->faces.n; f++) {
    rm_face *face = (rm_face *)mb->faces.v[f];
    int own = -1;
    for (i = 0; i < face->n; i++) {
      if (face->ni[i] >= 0) {
        ni[k++] = face->ni[i];
        continue;
      }
      if (own < 0) {
        fn[extra] = rm_face_normal(face);
        own = mb->nnorms + extra++;
      }
      ni[k++] = own;
    }
  }
  nn = mb->nnorms + extra;
  w_begin(w, "MeshNormals", NULL);
  w_int(w, (unsigned long)nn, ";\n");
  for (i = 0; i < nn; i++) {
    const D3DVECTOR *v = i < mb->nnorms ? &mb->norms[i] : &fn[i - mb->nnorms];
    w_float(w, v->x, ";");
    w_float(w, v->y, ";");
    w_float(w, v->z, ";");
    w_next(w, (unsigned long)i, (unsigned long)nn);
  }
  save_faces(w, mb, ni);
  w_end(w);
  free(ni);
  free(fn);
  return 0;
}

/* Writes the MeshMaterialList data object of a mesh builder. */
static int save_materials(xw *w, rm_mb *mb, D3DRMSAVEOPTIONS opt) {
  xmat *m = (xmat *)malloc(((size_t)mb->faces.n + 1) * sizeof(xmat));
  int *idx = (int *)malloc(((size_t)mb->faces.n + 1) * sizeof(int));
  int nm = 0, f, i;
  if (!m || !idx) {
    free(m);
    free(idx);
    return -1;
  }
  for (f = 0; f < mb->faces.n; f++) {
    rm_face *face = (rm_face *)mb->faces.v[f];
    for (i = 0; i < nm; i++)
      if (m[i].color == face->color && m[i].mat == face->material && m[i].tex == face->texture)
        break;
    if (i == nm) {
      m[nm].color = face->color;
      m[nm].mat = face->material;
      m[nm].tex = face->texture;
      nm++;
    }
    idx[f] = i;
  }
  w_begin(w, "MeshMaterialList", NULL);
  w_int(w, (unsigned long)nm, ";\n");
  w_int(w, (unsigned long)mb->faces.n, ";\n");
  for (f = 0; f < mb->faces.n; f++)
    w_int(w, (unsigned long)idx[f], f + 1 < mb->faces.n ? ",\n" : ";\n");
  if (mb->faces.n == 0)
    w_text(w, ";\n");
  for (i = 0; i < nm; i++)
    save_material(w, &m[i], opt);
  w_end(w);
  free(m);
  free(idx);
  return 0;
}

/* Writes a Mesh data object of a mesh builder. */
static int save_mesh(xw *w, rm_mb *mb, D3DRMSAVEOPTIONS opt) {
  int i;
  w_begin(w, "Mesh", mb->hdr.name);
  w_int(w, (unsigned long)mb->nverts, ";\n");
  for (i = 0; i < mb->nverts; i++) {
    w_float(w, mb->verts[i].p.x, ";");
    w_float(w, mb->verts[i].p.y, ";");
    w_float(w, mb->verts[i].p.z, ";");
    w_next(w, (unsigned long)i, (unsigned long)mb->nverts);
  }
  save_faces(w, mb, NULL);
  if ((opt & D3DRMXOFSAVE_NORMALS) && save_normals(w, mb))
    return -1;
  if (opt & D3DRMXOFSAVE_TEXTURECOORDINATES) {
    w_begin(w, "MeshTextureCoords", NULL);
    w_int(w, (unsigned long)mb->nverts, ";\n");
    for (i = 0; i < mb->nverts; i++) {
      w_float(w, mb->verts[i].u, ";");
      w_float(w, mb->verts[i].v, ";");
      w_next(w, (unsigned long)i, (unsigned long)mb->nverts);
    }
    w_end(w);
  }
  if (mb->colsrc == D3DRMCOLOR_FROMVERTEX) {
    w_begin(w, "MeshVertexColors", NULL);
    w_int(w, (unsigned long)mb->nverts, ";\n");
    for (i = 0; i < mb->nverts; i++) {
      D3DCOLOR c = mb->verts[i].color;
      w_int(w, (unsigned long)i, ";");
      w_float(w, D3DRMColorGetRed(c), ";");
      w_float(w, D3DRMColorGetGreen(c), ";");
      w_float(w, D3DRMColorGetBlue(c), ";");
      w_float(w, D3DRMColorGetAlpha(c), ";;");
      w_next(w, (unsigned long)i, (unsigned long)mb->nverts);
    }
    w_end(w);
  }
  if ((opt & D3DRMXOFSAVE_MATERIALS) && save_materials(w, mb, opt))
    return -1;
  w_end(w);
  return 0;
}

/* Writes a Frame data object: its transform, its meshes and its child
 * frames. */
static int save_frame(xw *w, rm_frame *f, D3DRMSAVEOPTIONS opt, int depth) {
  int i, r, c;
  if (depth > MAX_FRAMES)
    return 0;
  w_begin(w, "Frame", f->hdr.name);
  w_begin(w, "FrameTransformMatrix", NULL);
  for (r = 0; r < 4; r++)
    for (c = 0; c < 4; c++)
      w_float(w, f->m[r][c], r == 3 && c == 3 ? ";;\n" : ",");
  w_end(w);
  for (i = 0; i < f->visuals.n; i++) {
    rm_obj *o = (rm_obj *)f->visuals.v[i];
    if (o->kind == RM_KIND_MB) {
      if (save_mesh(w, (rm_mb *)o, opt))
        return -1;
    } else if (o->kind == RM_KIND_MESH) {
      rm_mb *mb = rm_mb_new(f->hdr.rm);
      int bad = !mb || rm_mb_AddMesh(mb, (rm_mesh *)o) != D3DRM_OK;
      if (!bad) {
        if (o->name)
          rm_obj_SetName(&mb->hdr, o->name);
        bad = save_mesh(w, mb, opt);
      }
      rm_unref(mb);
      if (bad)
        return -1;
    }
  }
  for (i = 0; i < f->children.n; i++)
    if (save_frame(w, (rm_frame *)f->children.v[i], opt, depth + 1))
      return -1;
  w_end(w);
  return 0;
}

/* Starts a DirectX file in memory and writes its header. The compressed
 * format is the binary format in compressed blocks. */
static HRESULT w_open(xw *w, LPCSTR name, D3DRMXOFFORMAT fmt) {
  memset(w, 0, sizeof(*w));
  if (!name)
    return D3DRMERR_BADVALUE;
  if (fmt != D3DRMXOF_TEXT && fmt != D3DRMXOF_BINARY && fmt != D3DRMXOF_COMPRESSED)
    return D3DRMERR_BADVALUE;
  w->bin = fmt != D3DRMXOF_TEXT;
  put(w, w->bin ? "xof 0302bin 0032" : "xof 0302txt 0032\n", w->bin ? 16 : 17);
  w_begin(w, "Header", NULL);
  w_int(w, 1, ";\n");
  w_int(w, 0, ";\n");
  w_int(w, 1, ";\n");
  w_end(w);
  return D3DRM_OK;
}

/* Gives the compressed form of a file of the binary format: the header,
 * the size of the file, then blocks of at most 32768 bytes. */
static int compress(const rm_buf *in, rm_buf *out) {
  unsigned char b[4];
  size_t pos = 16;
  b[0] = (unsigned char)in->n;
  b[1] = (unsigned char)(in->n >> 8);
  b[2] = (unsigned char)(in->n >> 16);
  b[3] = (unsigned char)(in->n >> 24);
  if (rm_buf_add(out, "xof 0302bzip0032", 16) || rm_buf_add(out, b, 4))
    return -1;
  while (pos < in->n) {
    size_t n = in->n - pos < 32768 ? in->n - pos : 32768, at = out->n, c;
    if (rm_buf_add(out, "\0\0\0\0CK", 6) || rm_deflate(in->d + pos, n, out))
      return -1;
    c = out->n - at - 4;
    if (c > 0xFFFF)
      return -1;
    out->d[at] = (unsigned char)n;
    out->d[at + 1] = (unsigned char)(n >> 8);
    out->d[at + 2] = (unsigned char)c;
    out->d[at + 3] = (unsigned char)(c >> 8);
    pos += n;
  }
  return 0;
}

/* Writes the file in memory to the disk. Gives D3DRM_OK, or an error. */
static HRESULT w_close(xw *w, LPCSTR name, D3DRMXOFFORMAT fmt, int bad) {
  rm_buf z = {NULL, 0, 0};
  const rm_buf *b = &w->buf;
  FILE *f;
  HRESULT hr = D3DRM_OK;
  flush(w);
  free(w->pend);
  if (bad || w->err)
    hr = D3DRMERR_BADALLOC;
  else if (fmt == D3DRMXOF_COMPRESSED && compress(&w->buf, &z))
    hr = D3DRMERR_BADALLOC;
  if (fmt == D3DRMXOF_COMPRESSED)
    b = &z;
  if (hr == D3DRM_OK) {
    f = fopen(name, "wb");
    if (!f)
      hr = D3DRMERR_BADFILE;
    else {
      int bad_write = b->n && fwrite(b->d, 1, b->n, f) != b->n;
      if (fclose(f) != 0 || bad_write)
        hr = D3DRMERR_BADFILE;
    }
  }
  free(z.d);
  free(w->buf.d);
  return hr;
}

/* IDirect3DRMMeshBuilder::Save: writes the mesh builder to a file. */
HRESULT rm_mb_Save(rm_mb *mb, LPCSTR name, D3DRMXOFFORMAT fmt, D3DRMSAVEOPTIONS opt) {
  xw w;
  HRESULT hr = w_open(&w, name, fmt);
  if (hr != D3DRM_OK)
    return hr;
  return w_close(&w, name, fmt, save_mesh(&w, mb, opt));
}

/* IDirect3DRMFrame2::Save: writes the frame, its meshes and its child
 * frames to a file. */
HRESULT rm_frame_Save(rm_frame *f, LPCSTR name, D3DRMXOFFORMAT fmt, D3DRMSAVEOPTIONS opt) {
  xw w;
  HRESULT hr = w_open(&w, name, fmt);
  if (hr != D3DRM_OK)
    return hr;
  return w_close(&w, name, fmt, save_frame(&w, f, opt, 0));
}
