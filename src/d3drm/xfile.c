/* xfile.c - the reader of DirectX files (.x) for Direct3D retained
 * mode: the text format and the binary format.
 *
 * The reader makes a tree of data objects. It does not use the
 * templates: it keeps the numbers and the strings of each data object
 * in their order, and the loaders (xload.c) know the layout of each
 * standard template.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>

#include "d3drm_int.h"

/* The tokens. */
enum { T_END, T_NAME, T_STRING, T_NUM, T_GUID, T_OBRACE, T_CBRACE, T_SEP, T_TEMPLATE, T_OTHER,
       T_ERR };

/* The token numbers of the binary format. */
enum {
  B_NAME = 1,
  B_STRING = 2,
  B_INTEGER = 3,
  B_GUID = 5,
  B_INTEGER_LIST = 6,
  B_FLOAT_LIST = 7,
  B_OBRACE = 10,
  B_CBRACE = 11,
  B_COMMA = 19,
  B_SEMICOLON = 20,
  B_TEMPLATE = 31
};

/* The maximum depth of data objects in a file. */
#define MAX_DEPTH 64

/* The state of the reader. */
typedef struct lexer {
  const unsigned char *d;
  long n, i;
  int bin, f64;
  unsigned long left; /* the numbers that remain in a binary list */
  int list;           /* the kind of that list */
  char *text;         /* the text of the last name or string */
  size_t cap;
  double num;
  GUID guid;
  int nomem;
} lexer;

/* Gives a little-endian value of n bytes at p. */
static unsigned long le(const unsigned char *p, int n) {
  unsigned long v = 0;
  int i;
  for (i = n - 1; i >= 0; i--)
    v = (v << 8) | p[i];
  return v;
}

/* Puts n bytes of s in the text buffer. Gives 0, or -1 when no memory. */
static int set_text(lexer *x, const unsigned char *s, size_t n) {
  if (n + 1 > x->cap) {
    char *t = (char *)realloc(x->text, n + 1);
    if (!t) {
      x->nomem = 1;
      return -1;
    }
    x->text = t;
    x->cap = n + 1;
  }
  memcpy(x->text, s, n);
  x->text[n] = 0;
  return 0;
}

/* Gives the value of a hexadecimal digit, or -1. */
static int hex(int c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

/* Reads a GUID in the text form xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx.
 * Gives 0, or -1 when the text is not a GUID. */
static int parse_guid(const char *s, GUID *g) {
  unsigned char b[16];
  int i = 0, k;
  for (k = 0; *s && i < 32; s++) {
    int h = hex((unsigned char)*s);
    if (*s == '-' || *s == ' ')
      continue;
    if (h < 0)
      return -1;
    if (i & 1)
      b[k++] |= (unsigned char)h;
    else
      b[k] = (unsigned char)(h << 4);
    i++;
  }
  if (i != 32)
    return -1;
  g->Data1 = ((unsigned long)b[0] << 24) | ((unsigned long)b[1] << 16) |
             ((unsigned long)b[2] << 8) | b[3];
  g->Data2 = (unsigned short)((b[4] << 8) | b[5]);
  g->Data3 = (unsigned short)((b[6] << 8) | b[7]);
  memcpy(g->Data4, b + 8, 8);
  return 0;
}

/* Gives 1 when c can be in a name of the text format. */
static int name_char(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
         c == '_' || c == '-' || c == '.';
}

/* Reads the next token of the text format. */
static int next_text(lexer *x) {
  const unsigned char *d = x->d;
  long n = x->n;
  long i = x->i, s;
  int c;
  for (;;) {
    while (i < n && (d[i] == ' ' || d[i] == '\t' || d[i] == '\r' || d[i] == '\n'))
      i++;
    if (i < n && (d[i] == '#' || (d[i] == '/' && i + 1 < n && d[i + 1] == '/'))) {
      while (i < n && d[i] != '\n')
        i++;
      continue;
    }
    break;
  }
  if (i >= n) {
    x->i = i;
    return T_END;
  }
  c = d[i];
  s = i;
  if (c == '{' || c == '}' || c == ';' || c == ',') {
    x->i = i + 1;
    return c == '{' ? T_OBRACE : c == '}' ? T_CBRACE : T_SEP;
  }
  if (c == '"') {
    for (i++; i < n && d[i] != '"'; i++)
      ;
    if (i >= n)
      return T_ERR;
    x->i = i + 1;
    return set_text(x, d + s + 1, (size_t)(i - s - 1)) ? T_ERR : T_STRING;
  }
  if (c == '<') {
    for (i++; i < n && d[i] != '>'; i++)
      ;
    if (i >= n || set_text(x, d + s + 1, (size_t)(i - s - 1)) || parse_guid(x->text, &x->guid))
      return T_ERR;
    x->i = i + 1;
    return T_GUID;
  }
  if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.') {
    char buf[64];
    size_t k = 0;
    char *end;
    while (i < n && k + 1 < sizeof(buf) &&
           ((d[i] >= '0' && d[i] <= '9') || d[i] == '.' || d[i] == '-' || d[i] == '+' ||
            d[i] == 'e' || d[i] == 'E'))
      buf[k++] = (char)d[i++];
    buf[k] = 0;
    x->num = strtod(buf, &end);
    if (end == buf) {
      /* For example "..." in a template. */
      x->i = s + 1;
      return T_OTHER;
    }
    x->i = s + (long)(end - buf);
    return T_NUM;
  }
  if (name_char(c)) {
    while (i < n && name_char(d[i]))
      i++;
    x->i = i;
    if (set_text(x, d + s, (size_t)(i - s)))
      return T_ERR;
    return strcmp(x->text, "template") == 0 ? T_TEMPLATE : T_NAME;
  }
  /* The other characters are only in templates. */
  x->i = i + 1;
  return T_OTHER;
}

/* Gives 1 when n more bytes are in the file. */
static int have(const lexer *x, unsigned long n) {
  return (unsigned long)(x->n - x->i) >= n;
}

/* Reads the next token of the binary format. */
static int next_bin(lexer *x) {
  for (;;) {
    unsigned tok;
    unsigned long len;
    if (x->left > 0) {
      const unsigned char *p = x->d + x->i;
      int size = x->list == B_FLOAT_LIST && x->f64 ? 8 : 4;
      if (!have(x, (unsigned long)size))
        return T_ERR;
      if (x->list == B_INTEGER_LIST) {
        x->num = (double)le(p, 4);
      } else if (size == 4) {
        uint32_t u = (uint32_t)le(p, 4);
        float f;
        memcpy(&f, &u, 4);
        x->num = f;
      } else {
        uint64_t u = ((uint64_t)le(p + 4, 4) << 32) | le(p, 4);
        double f;
        memcpy(&f, &u, 8);
        x->num = f;
      }
      x->i += size;
      x->left--;
      return T_NUM;
    }
    if (x->i >= x->n)
      return T_END;
    if (!have(x, 2))
      return T_ERR;
    tok = (unsigned)le(x->d + x->i, 2);
    x->i += 2;
    switch (tok) {
    case B_NAME:
    case B_STRING:
      if (!have(x, 4))
        return T_ERR;
      len = le(x->d + x->i, 4);
      x->i += 4;
      if (!have(x, len) || set_text(x, x->d + x->i, (size_t)len))
        return T_ERR;
      x->i += (long)len;
      if (tok == B_NAME)
        return T_NAME;
      /* A string ends with a comma or a semicolon token. */
      if (!have(x, 2))
        return T_ERR;
      x->i += 2;
      return T_STRING;
    case B_INTEGER:
      if (!have(x, 4))
        return T_ERR;
      x->num = (double)le(x->d + x->i, 4);
      x->i += 4;
      return T_NUM;
    case B_GUID: {
      const unsigned char *p = x->d + x->i;
      if (!have(x, 16))
        return T_ERR;
      x->guid.Data1 = le(p, 4);
      x->guid.Data2 = (unsigned short)le(p + 4, 2);
      x->guid.Data3 = (unsigned short)le(p + 6, 2);
      memcpy(x->guid.Data4, p + 8, 8);
      x->i += 16;
      return T_GUID;
    }
    case B_INTEGER_LIST:
    case B_FLOAT_LIST:
      if (!have(x, 4))
        return T_ERR;
      x->left = le(x->d + x->i, 4);
      x->list = (int)tok;
      x->i += 4;
      continue;
    case B_OBRACE:
      return T_OBRACE;
    case B_CBRACE:
      return T_CBRACE;
    case B_COMMA:
    case B_SEMICOLON:
      return T_SEP;
    case B_TEMPLATE:
      return T_TEMPLATE;
    default:
      if ((tok >= 12 && tok <= 18) || (tok >= 40 && tok <= 52))
        return T_OTHER;
      return T_ERR;
    }
  }
}

/* Reads the next token. */
static int next(lexer *x) {
  return x->bin ? next_bin(x) : next_text(x);
}

/* Makes an empty node. */
static rm_xnode *node_new(void) {
  return (rm_xnode *)calloc(1, sizeof(rm_xnode));
}

/* Frees a node and its children. */
void rm_x_free(rm_xnode *n) {
  unsigned i;
  if (!n)
    return;
  for (i = 0; i < n->nkids; i++)
    rm_x_free(n->kids[i]);
  for (i = 0; i < n->nstr; i++)
    free(n->str[i]);
  free(n->kids);
  free(n->str);
  free(n->num);
  free(n->type);
  free(n->name);
  free(n);
}

/* Adds a child to a node. Gives 0, or -1 when no memory. */
static int add_kid(rm_xnode *n, rm_xnode *k) {
  if (n->nkids == n->capkids) {
    unsigned cap = n->capkids ? n->capkids * 2 : 4;
    rm_xnode **v = (rm_xnode **)realloc(n->kids, cap * sizeof(*v));
    if (!v)
      return -1;
    n->kids = v;
    n->capkids = cap;
  }
  n->kids[n->nkids++] = k;
  return 0;
}

/* Adds a number to a node. Gives 0, or -1 when no memory. */
static int add_num(rm_xnode *n, double v) {
  if (n->nnum == n->capnum) {
    unsigned cap = n->capnum ? n->capnum * 2 : 16;
    double *p = (double *)realloc(n->num, cap * sizeof(*p));
    if (!p)
      return -1;
    n->num = p;
    n->capnum = cap;
  }
  n->num[n->nnum++] = v;
  return 0;
}

/* Adds a copy of a string to a node. Gives 0, or -1 when no memory. */
static int add_str(rm_xnode *n, const char *s) {
  char *c = rm_strdup(s);
  char **v;
  if (!c)
    return -1;
  v = (char **)realloc(n->str, (n->nstr + 1) * sizeof(*v));
  if (!v) {
    free(c);
    return -1;
  }
  n->str = v;
  n->str[n->nstr++] = c;
  return 0;
}

static HRESULT parse_object(lexer *x, rm_xnode *parent, int depth);

/* Reads a reference, after its open brace. */
static HRESULT parse_ref(lexer *x, rm_xnode *parent) {
  rm_xnode *r = node_new();
  int t;
  if (!r || add_kid(parent, r)) {
    free(r);
    return D3DRMERR_BADALLOC;
  }
  while ((t = next(x)) != T_CBRACE) {
    if (t == T_NAME && !r->name) {
      r->name = rm_strdup(x->text);
      if (!r->name)
        return D3DRMERR_BADALLOC;
    } else if (t == T_GUID) {
      r->guid = x->guid;
      r->has_guid = 1;
    } else if (t != T_SEP) {
      return D3DRMERR_BADFILE;
    }
  }
  return D3DRM_OK;
}

/* Reads the contents of a data object, after its open brace. */
static HRESULT parse_body(lexer *x, rm_xnode *n, int depth) {
  for (;;) {
    HRESULT hr;
    switch (next(x)) {
    case T_CBRACE:
      return D3DRM_OK;
    case T_NUM:
      if (add_num(n, x->num))
        return D3DRMERR_BADALLOC;
      break;
    case T_STRING:
      if (add_str(n, x->text))
        return D3DRMERR_BADALLOC;
      break;
    case T_GUID:
      n->guid = x->guid;
      n->has_guid = 1;
      break;
    case T_SEP:
      break;
    case T_NAME:
      hr = parse_object(x, n, depth + 1);
      if (hr != D3DRM_OK)
        return hr;
      break;
    case T_OBRACE:
      hr = parse_ref(x, n);
      if (hr != D3DRM_OK)
        return hr;
      break;
    default:
      return x->nomem ? D3DRMERR_BADALLOC : D3DRMERR_BADFILE;
    }
  }
}

/* Reads a data object, after the name of its template. */
static HRESULT parse_object(lexer *x, rm_xnode *parent, int depth) {
  rm_xnode *n;
  int t;
  if (depth > MAX_DEPTH)
    return D3DRMERR_BADFILE;
  n = node_new();
  if (!n || add_kid(parent, n)) {
    free(n);
    return D3DRMERR_BADALLOC;
  }
  n->type = rm_strdup(x->text);
  if (!n->type)
    return D3DRMERR_BADALLOC;
  t = next(x);
  if (t == T_NAME) {
    n->name = rm_strdup(x->text);
    if (!n->name)
      return D3DRMERR_BADALLOC;
    t = next(x);
  }
  if (t == T_GUID) {
    n->guid = x->guid;
    n->has_guid = 1;
    t = next(x);
  }
  if (t != T_OBRACE)
    return D3DRMERR_BADFILE;
  return parse_body(x, n, depth);
}

/* Skips a template, after the word "template". */
static HRESULT skip_template(lexer *x) {
  int depth = 0, t;
  if (next(x) != T_NAME || next(x) != T_OBRACE)
    return D3DRMERR_BADFILE;
  for (;;) {
    t = next(x);
    if (t == T_OBRACE)
      depth++;
    else if (t == T_CBRACE && depth-- == 0)
      return D3DRM_OK;
    else if (t == T_END || t == T_ERR)
      return D3DRMERR_BADFILE;
  }
}

/* Adds the named data objects under n to a list. */
static int collect(rm_xnode *n, rm_xnode ***v, unsigned *count, unsigned *cap) {
  unsigned i;
  if (n->type && n->name) {
    if (*count == *cap) {
      unsigned c = *cap ? *cap * 2 : 32;
      rm_xnode **p = (rm_xnode **)realloc(*v, c * sizeof(*p));
      if (!p)
        return -1;
      *v = p;
      *cap = c;
    }
    (*v)[(*count)++] = n;
  }
  for (i = 0; i < n->nkids; i++)
    if (collect(n->kids[i], v, count, cap))
      return -1;
  return 0;
}

/* Finds the object of each reference under n, by name or by GUID. */
static void resolve(rm_xnode *n, rm_xnode **v, unsigned count) {
  unsigned i;
  if (!n->type) {
    for (i = 0; i < count && !n->target; i++)
      if (n->name && strcmp(v[i]->name, n->name) == 0)
        n->target = v[i];
    for (i = 0; i < count && !n->target; i++)
      if (n->has_guid && v[i]->has_guid && rm_guid_eq(&n->guid, &v[i]->guid))
        n->target = v[i];
  }
  for (i = 0; i < n->nkids; i++)
    resolve(n->kids[i], v, count);
}

/* Decodes a compressed DirectX file (the formats "tzip" and "bzip").
 * After the header and the size of the whole file, each block has its
 * size, the size of its data, the letters "CK" and deflate data. A block
 * can use the bytes of the blocks before it. out gets a file of the text
 * or the binary format. */
static HRESULT unzip(const unsigned char *d, long n, rm_buf *out) {
  long pos = 20;
  unsigned char head[16];
  memcpy(head, d, 16);
  memcpy(head + 8, d[8] == 't' ? "txt " : "bin ", 4);
  if (n < 20 || rm_buf_add(out, head, 16))
    return D3DRMERR_BADFILE;
  while (pos + 4 <= n) {
    unsigned long usize = le(d + pos, 2), csize = le(d + pos + 2, 2);
    size_t before = out->n;
    pos += 4;
    if (csize < 2 || (unsigned long)(n - pos) < csize || d[pos] != 'C' || d[pos + 1] != 'K')
      return D3DRMERR_BADFILE;
    if (rm_inflate(d + pos + 2, csize - 2, out) || out->n - before != usize)
      return D3DRMERR_BADFILE;
    if (out->n > 64UL * 1024 * 1024)
      return D3DRMERR_BADFILE;
    pos += (long)csize;
  }
  return D3DRM_OK;
}

/* Reads a DirectX file in memory. The children of *root are the top
 * level data objects of the file. */
HRESULT rm_x_parse(const unsigned char *d, long n, rm_xnode **root) {
  lexer x;
  rm_xnode *r;
  rm_xnode **named = NULL;
  unsigned count = 0, cap = 0;
  HRESULT hr = D3DRM_OK;
  *root = NULL;
  if (!d || n < 16 || memcmp(d, "xof ", 4) != 0)
    return D3DRMERR_BADFILE;
  memset(&x, 0, sizeof(x));
  if (memcmp(d + 8, "txt ", 4) == 0)
    x.bin = 0;
  else if (memcmp(d + 8, "bin ", 4) == 0)
    x.bin = 1;
  else if (memcmp(d + 8, "tzip", 4) == 0 || memcmp(d + 8, "bzip", 4) == 0) {
    rm_buf b = {NULL, 0, 0};
    HRESULT hr2 = unzip(d, n, &b);
    if (hr2 == D3DRM_OK)
      hr2 = rm_x_parse(b.d, (long)b.n, root);
    free(b.d);
    return hr2;
  } else
    return D3DRMERR_BADFILE;
  x.f64 = memcmp(d + 12, "0064", 4) == 0;
  x.d = d;
  x.n = n;
  x.i = 16;
  r = node_new();
  if (!r)
    return D3DRMERR_BADALLOC;
  while (hr == D3DRM_OK) {
    int t = next(&x);
    if (t == T_END)
      break;
    if (t == T_TEMPLATE)
      hr = skip_template(&x);
    else if (t == T_NAME)
      hr = parse_object(&x, r, 1);
    else if (t != T_SEP)
      hr = x.nomem ? D3DRMERR_BADALLOC : D3DRMERR_BADFILE;
  }
  if (hr == D3DRM_OK && collect(r, &named, &count, &cap))
    hr = D3DRMERR_BADALLOC;
  if (hr == D3DRM_OK)
    resolve(r, named, count);
  free(named);
  free(x.text);
  if (hr != D3DRM_OK) {
    rm_x_free(r);
    return hr;
  }
  *root = r;
  return D3DRM_OK;
}

/* Gives the data object of a node: the object of a reference, or the
 * node. Gives NULL for a reference that has no object. */
rm_xnode *rm_x_deref(rm_xnode *n) {
  return n && !n->type ? n->target : n;
}
