/* shader.c - the shaders of Direct3D 8 and 9 in softgfx.
 *
 * softgfx changes a vertex shader (vs_1_0, vs_1_1) into an ARB vertex
 * program and a pixel shader (ps_1_0 to ps_1_4) into an ARB fragment
 * program. softgl runs the programs. A shader object keeps its tokens
 * and a small cache of programs: the text of a program changes with
 * the texture targets of the stages and with the fog (the key, see
 * d3dcore.h). Refer to docs/shaders.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shader_int.h"

/* The fields of the tokens. */
#define TOK_COISSUE 0x40000000UL
#define TOK_REL 0x2000UL         /* relative address (a0.x) of a source */
#define TOK_SAT 0x00100000UL     /* the saturate modifier of a destination */
#define MOD_NONE 0
#define MOD_NEG 1
#define MOD_BIAS 2
#define MOD_BIASNEG 3
#define MOD_SIGN 4
#define MOD_SIGNNEG 5
#define MOD_COMP 6
#define MOD_X2 7
#define MOD_X2NEG 8
#define MOD_DZ 9
#define MOD_DW 10

/* The largest value of a register of a pixel shader
 * (D3DCAPS8.MaxPixelShaderValue). */
#define PS_RANGE "8.0"

/* ---- Text ---- */

/* Adds the printf text fmt to b. */
void sh_put(sbuf *b, const char *fmt, ...) {
  va_list ap;
  int n;
  for (;;) {
    size_t room = b->cap - b->len;
    va_start(ap, fmt);
    n = b->p ? vsnprintf(b->p + b->len, room, fmt, ap) : -1;
    va_end(ap);
    if (n >= 0 && (size_t)n < room) {
      b->len += (size_t)n;
      return;
    }
    if (b->err)
      return;
    {
      size_t cap = b->cap ? b->cap * 2 : 1024;
      char *p;
      while (n >= 0 && cap < b->len + (size_t)n + 1)
        cap *= 2;
      p = (char *)realloc(b->p, cap);
      if (!p) {
        b->err = 1;
        return;
      }
      b->p = p;
      b->cap = cap;
    }
  }
}

/* ---- The tokens ---- */

/* Gives the number of parameter tokens of the instruction op of a
 * shader, or -1 for an opcode that the shader cannot use. ps14 is 1
 * for ps_1_4. */
static int op_params(int op, int pixel, int ps14) {
  /* The parameters of the opcodes 0 to 24 (vertex shader arithmetic). */
  static const signed char vs_ops[25] = {0, 2, 3, 3, 4, 3, 2, 2, 3, 3, 3, 3, 3,
                                         3, 2, 2, 2, 3, 4, 2, 3, 3, 3, 3, 3};
  if (op >= 0 && op <= SH_M3x2) {
    if (pixel)
      return (op <= SH_MUL || op == SH_DP3 || op == SH_DP4 || op == SH_LRP) ? vs_ops[op] : -1;
    return op == SH_LRP ? -1 : vs_ops[op];
  }
  switch (op) {
  case SH_DEF:
    return 5;
  case SH_DCL:
    return pixel ? -1 : 2;
  case SH_EXPP:
  case SH_LOGP:
    return pixel ? -1 : 2;
  }
  if (!pixel)
    return -1;
  switch (op) {
  case SH_CND:
  case SH_CMP:
    return 4;
  case SH_PHASE:
    return ps14 ? 0 : -1;
  case SH_BEM:
    return ps14 ? 3 : -1;
  case SH_TEXCOORD: /* texcrd of ps_1_4 has a source */
  case SH_TEX:      /* texld of ps_1_4 has a source */
    return ps14 ? 2 : 1;
  case SH_TEXKILL:
    return 1;
  case SH_TEXDEPTH:
    return ps14 ? 1 : -1;
  case SH_TEXM3x3SPEC:
    return ps14 ? -1 : 3;
  case SH_TEXBEM:
  case SH_TEXBEML:
  case SH_TEXREG2AR:
  case SH_TEXREG2GB:
  case SH_TEXM3x2PAD:
  case SH_TEXM3x2TEX:
  case SH_TEXM3x3PAD:
  case SH_TEXM3x3TEX:
  case SH_TEXM3x3VSPEC:
  case SH_TEXREG2RGB:
  case SH_TEXDP3TEX:
  case SH_TEXM3x2DEPTH:
  case SH_TEXDP3:
  case SH_TEXM3x3:
    return ps14 ? -1 : 2;
  default:
    return -1;
  }
}

/* ---- The translation ---- */

/* The state of a translation. */
typedef struct xlat {
  sbuf head, body;
  sbuf pend;          /* the writes of a co-issued pair, after its two parts */
  int pixel;
  int ver;            /* major * 16 + minor */
  uint32_t key;
  int fail;
  uint8_t def[96];    /* 1 for a constant that the shader defines */
  int use_cs;         /* the vertex program uses the shifted constants */
  int use_bump;       /* the fragment program uses the bump matrices */
  const signed char *slot; /* the attribute of each input register (vertex) */
  int pad[2];         /* the destinations of the texm3x2pad and texm3x3pad */
  int npad;
  DWORD flags;        /* D3DC_SH_ */
} xlat;

/* Gives the name of component c (0 to 3). */
static char comp(int c) {
  return "xyzw"[c & 3];
}

/* Writes the swizzle of the source token t to out. Gives "" for no
 * swizzle. */
static void swizzle(DWORD t, char *out) {
  int c[4], i;
  for (i = 0; i < 4; i++)
    c[i] = (int)((t >> (16 + 2 * i)) & 3);
  if (c[0] == 0 && c[1] == 1 && c[2] == 2 && c[3] == 3) {
    out[0] = 0;
  } else if (c[0] == c[1] && c[1] == c[2] && c[2] == c[3]) {
    out[0] = '.';
    out[1] = comp(c[0]);
    out[2] = 0;
  } else {
    out[0] = '.';
    for (i = 0; i < 4; i++)
      out[1 + i] = comp(c[i]);
    out[5] = 0;
  }
}

/* Writes the write mask of the destination token t to out. Gives ""
 * for all the components. */
static void wmask(DWORD t, char *out) {
  int m = (int)((t >> 16) & 15), i, n = 0;
  if (m == 15 || m == 0) {
    out[0] = 0;
    return;
  }
  out[n++] = '.';
  for (i = 0; i < 4; i++)
    if (m & (1 << i))
      out[n++] = comp(i);
  out[n] = 0;
}

/* Writes the name of the register of the source or destination token t
 * (without the swizzle and the modifier) to out. */
static void reg_name(xlat *x, DWORD t, int dst, char *out) {
  int type = reg_type(t), n = reg_num(t);
  int ps14 = x->ver >= 0x14;
  out[0] = 0;
  if (x->pixel) {
    switch (type) {
    case RT_TEMP:
      if (n < (ps14 ? 6 : 2)) {
        sprintf(out, "R%d", n);
        return;
      }
      break;
    case RT_INPUT:
      if (n < 2 && !dst) {
        strcpy(out, n ? "fragment.color.secondary" : "fragment.color.primary");
        return;
      }
      break;
    case RT_CONST:
      if (n < 8 && !dst) {
        sprintf(out, x->def[n] ? "K%d" : "c[%d]", n);
        return;
      }
      break;
    case RT_TEXTURE:
      if (n < (ps14 ? 6 : 4)) {
        if (ps14)
          sprintf(out, "fragment.texcoord[%d]", n);
        else
          sprintf(out, "T%d", n);
        if (!ps14 || !dst)
          return;
      }
      break;
    }
  } else {
    switch (type) {
    case RT_TEMP:
      if (n < 12) {
        sprintf(out, "R%d", n);
        return;
      }
      break;
    case RT_INPUT:
      if (n < 16 && !dst && x->slot[n] >= 0) {
        sprintf(out, "vertex.attrib[%d]", x->slot[n]);
        return;
      }
      break;
    case RT_CONST:
      if (n < 96 && !dst) {
        if (t & TOK_REL) {
          if (n > 63) {
            x->use_cs = 1;
            sprintf(out, "cs[A0.x + %d]", n - 32);
          } else {
            sprintf(out, "c[A0.x + %d]", n);
          }
        } else {
          sprintf(out, x->def[n] ? "K%d" : "c[%d]", n);
        }
        return;
      }
      break;
    case RT_ADDR:
      if (n == 0 && dst) {
        strcpy(out, "A0");
        return;
      }
      break;
    case RT_RASTOUT:
      if (dst && n <= 2) {
        static const char *const ras[3] = {"OPOS", "OFOG", "result.pointsize"};
        strcpy(out, ras[n]);
        if (n == 2)
          x->flags |= D3DC_SH_PSIZE;
        return;
      }
      break;
    case RT_ATTROUT:
      if (dst && n < 2) {
        strcpy(out, n ? "result.color.secondary" : "result.color");
        return;
      }
      break;
    case RT_TEXCRDOUT:
      if (dst && n < 8) {
        sprintf(out, "result.texcoord[%d]", n);
        return;
      }
      break;
    }
  }
  out[0] = 0;
  x->fail = 1;
}

/* Gives a scratch register of the instruction: S0 to S3. */
static const char *scratch(int i) {
  static const char *const s[4] = {"S0", "S1", "S2", "S3"};
  return s[i & 3];
}

/* Writes the source token t to out, with its swizzle and its modifier.
 * A modifier that the programs do not have (the pixel shaders) goes
 * through the scratch register i. plain 1 asks for a register name
 * without swizzle and negation: the source then goes through the
 * scratch register when it has one. */
static void source(xlat *x, DWORD t, int i, int plain, char *out) {
  char name[48], swz[8];
  int mod = (int)((t >> 24) & 15);
  const char *s = scratch(i);
  reg_name(x, t, 0, name);
  swizzle(t, swz);
  if (!x->pixel && mod > MOD_NEG)
    x->fail = 1;
  switch (mod) {
  case MOD_NONE:
  case MOD_DZ: /* texld and texcrd do the projection */
  case MOD_DW:
    if (plain && swz[0]) {
      put(&x->body, "MOV %s, %s%s;\n", s, name, swz);
      strcpy(out, s);
    } else {
      sprintf(out, "%s%s", name, swz);
    }
    return;
  case MOD_NEG:
    if (plain) {
      put(&x->body, "MOV %s, -%s%s;\n", s, name, swz);
      strcpy(out, s);
    } else {
      sprintf(out, "-%s%s", name, swz);
    }
    return;
  case MOD_BIAS:
    put(&x->body, "SUB %s, %s%s, 0.5;\n", s, name, swz);
    break;
  case MOD_BIASNEG:
    put(&x->body, "SUB %s, 0.5, %s%s;\n", s, name, swz);
    break;
  case MOD_SIGN:
    put(&x->body, "MAD %s, %s%s, 2.0, -1.0;\n", s, name, swz);
    break;
  case MOD_SIGNNEG:
    put(&x->body, "MAD %s, %s%s, -2.0, 1.0;\n", s, name, swz);
    break;
  case MOD_COMP:
    put(&x->body, "SUB %s, 1.0, %s%s;\n", s, name, swz);
    break;
  case MOD_X2:
    put(&x->body, "ADD %s, %s%s, %s%s;\n", s, name, swz, name, swz);
    break;
  case MOD_X2NEG:
    put(&x->body, "ADD %s, -%s%s, -%s%s;\n", s, name, swz, name, swz);
    break;
  default:
    x->fail = 1;
    break;
  }
  strcpy(out, s);
}

/* Writes the scalar source token t to out: the component of the last
 * place of its swizzle (Direct3D asks for one component). */
static void scalar(xlat *x, DWORD t, char *out) {
  char name[48];
  int mod = (int)((t >> 24) & 15);
  reg_name(x, t, 0, name);
  if (mod > MOD_NEG)
    x->fail = 1;
  sprintf(out, "%s%s.%c", mod == MOD_NEG ? "-" : "", name, comp((int)(t >> 22)));
}

/* Gives the texture target of stage n for the key. */
static const char *target(const xlat *x, int n) {
  switch ((x->key >> (3 * n)) & 3) {
  case D3DC_SH_CUBE:
    return "CUBE";
  case D3DC_SH_3D:
    return "3D";
  default:
    return "2D";
  }
}

/* Gives the texture instruction of stage n of ps_1_1 to ps_1_3: TXP
 * when the stage divides the coordinates by the last one. */
static const char *tex_op(const xlat *x, int n) {
  return (x->key >> (3 * n + 2)) & 1 ? "TXP" : "TEX";
}

/* Gives the multiplier of the shift field of a destination token, or
 * NULL for no shift (and for a value that is not correct). */
static const char *shift_scale(DWORD t) {
  static const char *const scale[16] = {NULL, "2.0", "4.0", "8.0", NULL,    NULL,   NULL, NULL,
                                        NULL, NULL,  NULL,  NULL,  NULL, "0.125", "0.25", "0.5"};
  return scale[(t >> 24) & 15];
}

/* Writes the result D of a pixel shader instruction that goes through a
 * temporary (a shift or a co-issued pair) to its destination token t.
 * A shift that makes the value larger keeps it in the range of the
 * registers. The write goes after the second part of a co-issued pair. */
static void ps_write(xlat *x, DWORD t, const char *d) {
  const char *scale = shift_scale(t);
  char name[48], mask[8];
  int sat = (t & TOK_SAT) != 0;
  reg_name(x, t, 1, name);
  wmask(t, mask);
  if (!scale) {
    put(&x->pend, "MOV%s %s%s, %s;\n", sat ? "_SAT" : "", name, mask, d);
  } else if (sat || scale[0] == '0') {
    put(&x->pend, "MUL%s %s%s, %s, %s;\n", sat ? "_SAT" : "", name, mask, d, scale);
  } else {
    put(&x->body, "MUL %s, %s, %s;\nMAX %s, %s, -" PS_RANGE ";\n", d, d, scale, d, d);
    put(&x->pend, "MIN %s%s, %s, " PS_RANGE ";\n", name, mask, d);
  }
}

/* Moves the pending writes into the program. */
static void flush(xlat *x) {
  if (x->pend.len) {
    put(&x->body, "%s", x->pend.p);
    x->pend.len = 0;
    x->pend.p[0] = 0;
  }
}

/* Translates a DEF instruction: a constant of the shader. */
static void op_def(xlat *x, const DWORD *p) {
  int n = reg_num(p[0]);
  float f[4];
  if (reg_type(p[0]) != RT_CONST || n >= (x->pixel ? 8 : 96)) {
    x->fail = 1;
    return;
  }
  memcpy(f, p + 1, sizeof(f));
  x->def[n] = 1;
  put(&x->head, "PARAM K%d = {%.9g, %.9g, %.9g, %.9g};\n", n, f[0], f[1], f[2], f[3]);
}

/* Translates an instruction of a vertex shader. */
static void vs_op(xlat *x, int op, const DWORD *p) {
  static const char *const simple[SH_M3x2 + 1] = {
      NULL,  "MOV", "ADD", "SUB", "MAD", "MUL", NULL,  NULL,  "DP3",
      "DP4", "MIN", "MAX", "SLT", "SGE", NULL,  NULL,  "LIT", "DST",
      NULL,  "FRC", NULL,  NULL,  NULL,  NULL,  NULL};
  char d[48], m[8], s[3][64];
  int i, n = op_params(op, 0, 0);
  if (op == SH_NOP || op == SH_DCL)
    return;
  if (op == SH_DEF) {
    op_def(x, p);
    return;
  }
  reg_name(x, p[0], 1, d);
  wmask(p[0], m);
  if (op == SH_MOV && !strcmp(d, "A0")) {
    scalar(x, p[1], s[0]);
    put(&x->body, "ARL A0.x, %s;\n", s[0]);
    return;
  }
  if (!strcmp(d, "A0")) {
    x->fail = 1;
    return;
  }
  if (op <= SH_M3x2 && simple[op]) {
    for (i = 1; i < n; i++)
      source(x, p[i], i - 1, 0, s[i - 1]);
    put(&x->body, "%s %s%s", simple[op], d, m);
    for (i = 1; i < n; i++)
      put(&x->body, ", %s", s[i - 1]);
    put(&x->body, ";\n");
    return;
  }
  switch (op) {
  case SH_RCP:
  case SH_RSQ:
  case SH_EXP:
  case SH_EXPP:
    scalar(x, p[1], s[0]);
    put(&x->body, "%s %s%s, %s;\n",
        op == SH_RCP ? "RCP" : op == SH_RSQ ? "RSQ" : op == SH_EXP ? "EX2" : "EXP", d, m, s[0]);
    return;
  case SH_LOG:
  case SH_LOGP:
    /* The logarithm of the absolute value. */
    scalar(x, p[1], s[0]);
    put(&x->body, "ABS S0.x, %s;\n%s %s%s, S0.x;\n", s[0], op == SH_LOG ? "LG2" : "LOG", d, m);
    return;
  default: {
    /* The matrix instructions: m4x4 to m3x2. A row is a constant. */
    static const char cols[5] = {4, 4, 3, 3, 3}, rows[5] = {4, 3, 4, 3, 2};
    int k = op - SH_M4x4, r;
    char base[48];
    DWORD row = p[2];
    if (op < SH_M4x4 || op > SH_M3x2 || reg_type(row) != RT_CONST) {
      x->fail = 1;
      return;
    }
    source(x, p[1], 0, 0, s[0]);
    for (r = 0; r < rows[k]; r++) {
      if (!(m[0] == 0 || strchr(m, comp(r))))
        continue;
      reg_name(x, (row & ~0x7FFUL) | (DWORD)(reg_num(row) + r), 0, base);
      put(&x->body, "DP%d %s.%c, %s, %s;\n", cols[k], d, comp(r), s[0], base);
    }
    return;
  }
  }
}

/* Gives the texture coordinates of stage n in a fragment program. */
static void texcoord(char *out, int n) {
  sprintf(out, "fragment.texcoord[%d]", n);
}

/* Translates the end of a texm3x3 sequence: the third dot product to
 * MX.z. Gives the stage of the destination. */
static int m3x3_last(xlat *x, const DWORD *p, char *src) {
  char tc[32];
  int n = reg_num(p[0]);
  source(x, p[1], 0, 1, src);
  texcoord(tc, n);
  put(&x->body, "DP3 MX.z, %s, %s;\n", tc, src);
  x->npad = 0;
  return n;
}

/* Translates the reflection of texm3x3spec and texm3x3vspec: samples
 * stage n at the reflection of the eye vector E (S2) about the normal
 * MX. */
static void reflect_tex(xlat *x, int n) {
  put(&x->body,
      "DP3 S3.w, MX, S2;\nDP3 S3.x, MX, MX;\nRCP S3.x, S3.x;\nMUL S3.w, S3.w, S3.x;\n"
      "MUL S3.w, S3.w, 2.0;\nMAD S3, MX, S3.w, -S2;\nTEX T%d, S3, texture[%d], %s;\n",
      n, n, target(x, n));
}

/* Translates a texture address instruction of ps_1_1 to ps_1_3. */
static void ps_tex13(xlat *x, int op, const DWORD *p) {
  char tc[32], s[64], s2[64];
  int n = reg_num(p[0]);
  if (reg_type(p[0]) != RT_TEXTURE || n > 3) {
    x->fail = 1;
    return;
  }
  texcoord(tc, n);
  switch (op) {
  case SH_TEX:
    put(&x->body, "%s T%d, %s, texture[%d], %s;\n", tex_op(x, n), n, tc, n, target(x, n));
    break;
  case SH_TEXCOORD:
    put(&x->body, "MOV_SAT T%d, %s;\nMOV T%d.w, 1.0;\n", n, tc, n);
    break;
  case SH_TEXKILL:
    put(&x->body, "KIL %s.xyzz;\n", tc);
    break;
  case SH_TEXBEM:
  case SH_TEXBEML:
    /* u' = u + M00 r + M10 g, v' = v + M01 r + M11 g. */
    source(x, p[1], 0, 1, s);
    x->use_bump = 1;
    put(&x->body, "MAD S1, %s.x, bm[%d].xyxy, %s;\nMAD S1.xy, %s.y, bm[%d].zwzw, S1;\n", s, n,
        tc, s, n);
    put(&x->body, "TEX T%d, S1, texture[%d], %s;\n", n, n, target(x, n));
    if (op == SH_TEXBEML)
      put(&x->body, "MAD_SAT S1.x, %s.z, bl[%d].x, bl[%d].y;\nMUL T%d.xyz, T%d, S1.x;\n", s,
          n, n, n, n);
    break;
  case SH_TEXREG2AR:
  case SH_TEXREG2GB:
  case SH_TEXREG2RGB:
    source(x, p[1], 0, 1, s);
    put(&x->body, "TEX T%d, %s.%s, texture[%d], %s;\n", n, s,
        op == SH_TEXREG2AR ? "wxxx" : op == SH_TEXREG2GB ? "yzzz" : "xyzz", n, target(x, n));
    break;
  case SH_TEXM3x2PAD:
  case SH_TEXM3x3PAD:
    if (x->npad >= 2) {
      x->fail = 1;
      return;
    }
    source(x, p[1], 0, 1, s);
    x->pad[x->npad] = n;
    put(&x->body, "DP3 MX.%c, %s, %s;\n", comp(x->npad++), tc, s);
    break;
  case SH_TEXM3x2TEX:
  case SH_TEXM3x2DEPTH:
    source(x, p[1], 0, 1, s);
    put(&x->body, "DP3 MX.y, %s, %s;\n", tc, s);
    x->npad = 0;
    if (op == SH_TEXM3x2TEX) {
      put(&x->body, "MOV MX.zw, 0.0;\nTEX T%d, MX, texture[%d], %s;\n", n, n, target(x, n));
    } else {
      /* The depth is z / w; w = 0 gives 1. */
      put(&x->body, "RCP S1.x, MX.y;\nMUL_SAT result.depth.z, MX.x, S1.x;\n");
      x->flags |= D3DC_SH_DEPTH;
    }
    break;
  case SH_TEXM3x3TEX:
    m3x3_last(x, p, s);
    put(&x->body, "TEX T%d, MX, texture[%d], %s;\n", n, n, target(x, n));
    break;
  case SH_TEXM3x3:
    m3x3_last(x, p, s);
    put(&x->body, "MOV T%d, MX;\nMOV T%d.w, 1.0;\n", n, n);
    break;
  case SH_TEXM3x3SPEC:
    m3x3_last(x, p, s);
    source(x, p[2], 1, 1, s2);
    put(&x->body, "MOV S2, %s;\n", s2);
    reflect_tex(x, n);
    break;
  case SH_TEXM3x3VSPEC:
    /* The eye vector is in the w of the three texture coordinates. */
    put(&x->body, "MOV S2.x, fragment.texcoord[%d].w;\nMOV S2.y, fragment.texcoord[%d].w;\n",
        x->pad[0], x->pad[1]);
    m3x3_last(x, p, s);
    put(&x->body, "MOV S2.z, %s.w;\n", tc);
    reflect_tex(x, n);
    break;
  case SH_TEXDP3TEX:
    source(x, p[1], 0, 1, s);
    put(&x->body, "DP3 S1.x, %s, %s;\nMOV S1.yzw, 0.0;\nTEX T%d, S1, texture[%d], %s;\n", tc, s,
        n, n, target(x, n));
    break;
  case SH_TEXDP3:
    source(x, p[1], 0, 1, s);
    put(&x->body, "DP3 T%d, %s, %s;\n", n, tc, s);
    break;
  default:
    x->fail = 1;
    break;
  }
}

/* Translates a texture instruction of ps_1_4: texld, texcrd, texkill
 * and texdepth. */
static void ps_tex14(xlat *x, int op, const DWORD *p) {
  char d[48], m[8], s[64];
  int n = reg_num(p[0]), mod;
  if (op == SH_TEXKILL) {
    reg_name(x, p[0], 0, d);
    put(&x->body, "KIL %s.xyzz;\n", d);
    return;
  }
  if (reg_type(p[0]) != RT_TEMP || n > 5) {
    x->fail = 1;
    return;
  }
  if (op == SH_TEXDEPTH) {
    put(&x->body, "RCP S1.x, R%d.y;\nMUL_SAT result.depth.z, R%d.x, S1.x;\n", n, n);
    x->flags |= D3DC_SH_DEPTH;
    return;
  }
  reg_name(x, p[0], 1, d);
  wmask(p[0], m);
  mod = (int)((p[1] >> 24) & 15);
  source(x, p[1], 0, 1, s);
  if (mod == MOD_DZ || mod == MOD_DW) {
    /* Divide by z or w: S1 = (x/c, y/c, 1, 1). */
    put(&x->body, "RCP S1.w, %s.%c;\nMUL S1.xy, %s, S1.w;\nMOV S1.zw, 1.0;\n", s,
        mod == MOD_DZ ? 'z' : 'w', s);
    strcpy(s, "S1");
  }
  if (op == SH_TEX)
    put(&x->body, "TEX %s%s, %s, texture[%d], %s;\n", d, m, s, n, target(x, n));
  else
    put(&x->body, "MOV %s%s, %s;\nMOV %s.w, 1.0;\n", d, m, s, d);
}

/* Translates an arithmetic instruction of a pixel shader. paired is 1
 * for a part of a co-issued pair. */
static void ps_arith(xlat *x, int op, DWORD inst, const DWORD *p, int paired) {
  static const char *const simple[SH_LRP + 1] = {NULL,  "MOV", "ADD", "SUB", "MAD", "MUL", NULL,
                                                 NULL,  "DP3", "DP4", NULL,  NULL,  NULL,  NULL,
                                                 NULL,  NULL,  NULL,  NULL,  "LRP"};
  /* The result goes through D0 or D1 for a shift or a pair, else it
   * goes to the destination (the instructions read their sources
   * before they write). */
  int temp = paired || shift_scale(p[0]);
  const char *sat = !temp && (p[0] & TOK_SAT) ? "_SAT" : "";
  char d[64], mask[8], s[3][64];
  int i, n = op_params(op, 1, x->ver >= 0x14);
  if (temp) {
    strcpy(d, (inst & TOK_COISSUE) ? "D1" : "D0");
  } else {
    reg_name(x, p[0], 1, d);
    wmask(p[0], mask);
    strcat(d, mask);
  }
  /* bem and the cnd of ps_1_1 to ps_1_3 add a swizzle to a source. */
  for (i = 1; i < n; i++)
    source(x, p[i], i - 1, op == SH_BEM || (op == SH_CND && i == 1 && x->ver < 0x14),
           s[i - 1]);
  if (op <= SH_LRP && simple[op]) {
    put(&x->body, "%s%s %s", simple[op], sat, d);
    for (i = 1; i < n; i++)
      put(&x->body, ", %s", s[i - 1]);
    put(&x->body, ";\n");
  } else if (op == SH_CND) {
    /* d = s0 > 0.5 ? s1 : s2. ps_1_1 to ps_1_3 use the alpha of s0. */
    put(&x->body, "SUB S3, 0.5, %s%s;\n", s[0], x->ver < 0x14 ? ".w" : "");
    put(&x->body, "CMP%s %s, S3, %s, %s;\n", sat, d, s[1], s[2]);
  } else if (op == SH_CMP) {
    /* d = s0 >= 0 ? s1 : s2. */
    put(&x->body, "CMP%s %s, %s, %s, %s;\n", sat, d, s[0], s[2], s[1]);
  } else if (op == SH_BEM) {
    int st = reg_num(p[0]);
    x->use_bump = 1;
    put(&x->body, "MAD S3, %s.x, bm[%d].xyxy, %s;\nMAD%s %s, %s.y, bm[%d].zwzw, S3;\n", s[1],
        st, s[0], sat, d, s[1], st);
  } else {
    x->fail = 1;
    return;
  }
  if (temp)
    ps_write(x, p[0], d);
}

/* Translates the instructions of the shader at tok (after the version
 * token). */
static void translate_body(xlat *x, const DWORD *tok) {
  int ps14 = x->pixel && x->ver >= 0x14;
  for (;;) {
    DWORD inst = *tok++;
    int op = (int)(inst & 0xFFFF), n;
    if (op == SH_END)
      break;
    if (op == SH_COMMENT) {
      tok += (inst >> 16) & 0x7FFF;
      continue;
    }
    if (!(inst & TOK_COISSUE))
      flush(x);
    n = op_params(op, x->pixel, ps14);
    if (n < 0) {
      x->fail = 1;
      return;
    }
    if (!x->pixel)
      vs_op(x, op, tok);
    else if (op == SH_DEF)
      op_def(x, tok);
    else if (op == SH_NOP || op == SH_PHASE)
      ;
    else if (op >= SH_TEXCOORD && op != SH_CND && op != SH_CMP && op != SH_BEM)
      (ps14 ? ps_tex14 : ps_tex13)(x, op, tok);
    else
      ps_arith(x, op, inst, tok, (inst & TOK_COISSUE) || (tok[n] & TOK_COISSUE));
    if (x->fail)
      return;
    tok += n;
  }
  flush(x);
}

/* Writes the declarations and the end of the program of x to out. */
static void finish(xlat *x, sbuf *out) {
  int i;
  if (x->pixel) {
    static const char *const fog[4] = {NULL, "ARB_fog_linear", "ARB_fog_exp", "ARB_fog_exp2"};
    int f = (int)((x->key >> D3DC_SH_FOG_SHIFT) & 3);
    put(out, "!!ARBfp1.0\n");
    if (f)
      put(out, "OPTION %s;\n", fog[f]);
    put(out, "PARAM c[8] = { program.env[0..7] };\n");
    if (x->use_bump)
      put(out, "PARAM bm[8] = { program.env[8..15] };\nPARAM bl[8] = { program.env[16..23] };\n");
    put(out, "TEMP R0, R1, R2, R3, R4, R5, T0, T1, T2, T3, S0, S1, S2, S3, D0, D1, MX;\n");
  } else {
    put(out, "!!ARBvp1.0\nPARAM c[96] = { program.env[0..95] };\n");
    if (x->use_cs)
      put(out, "PARAM cs[64] = { program.env[32..95] };\n");
    put(out, "ADDRESS A0;\nTEMP ");
    for (i = 0; i < 12; i++)
      put(out, "R%d, ", i);
    put(out, "S0, S1, S2, S3, OPOS, OFOG;\nMOV OPOS, {0.0, 0.0, 0.0, 1.0};\nMOV OFOG, 1.0;\n");
  }
  put(out, "%s", x->head.p ? x->head.p : "");
  put(out, "%s", x->body.p ? x->body.p : "");
  if (x->pixel) {
    put(out, "MOV result.color, R0;\n");
  } else {
    /* Direct3D: z is 0 to w in clip space. GL: z is -w to w. */
    put(out, "MOV result.position.xyw, OPOS;\nMAD result.position.z, OPOS.z, 2.0, -OPOS.w;\n");
    if (x->key & D3DC_SH_FOGW)
      put(out, "MOV result.fogcoord.x, OPOS.w;\n");
    else
      put(out, "MOV result.fogcoord.x, OFOG.x;\n");
  }
  put(out, "END\n");
}

/* Checks the tokens of a shader. Gives the number of tokens with the
 * end token, or 0 when the shader is not correct. */
static UINT check_tokens(const DWORD *tok, int pixel, int *ver) {
  DWORD v = tok[0];
  UINT i = 1;
  int major = (int)((v >> 8) & 0xFF), minor = (int)(v & 0xFF), ps14;
  if ((v >> 16) != (pixel ? 0xFFFFu : 0xFFFEu) || major != 1)
    return 0;
  if (pixel ? minor > 4 : minor > 1)
    return 0;
  *ver = 0x10 | (minor ? minor : 1); /* ps_1_0 and vs_1_0 are 1.1 */
  ps14 = pixel && minor == 4;
  for (;;) {
    DWORD inst = tok[i++];
    int op = (int)(inst & 0xFFFF), n;
    if (op == SH_END)
      return i;
    if (op == SH_COMMENT) {
      i += (inst >> 16) & 0x7FFF;
      continue;
    }
    n = op_params(op, pixel, ps14);
    if (n < 0 || i > 0x10000)
      return 0;
    i += (UINT)n;
  }
}

/* The generic attributes of softgl that keep 4 floats: the others are
 * the normal, the secondary color and the fog coordinate (fewer values)
 * and the color (clamped). Attribute 0 is the position. */
static const signed char full_attribs[12] = {0, 1, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

/* Gives each input register of the mask used an attribute of
 * full_attribs in slot (-1 for a register that the shader does not
 * read). Gives 0 when the shader reads too many registers. */
static int assign_slots(uint32_t used, signed char *slot) {
  int r, n = 0;
  for (r = 0; r < 16; r++) {
    slot[r] = -1;
    if (used & (1u << r)) {
      if (n >= 12)
        return 0;
      slot[r] = full_attribs[n++];
    }
  }
  return 1;
}

/* Gives the next instruction of the shader tokens tok at *i (after the
 * version token): its token, and its parameters in *p and *n. Skips
 * the comments. sm2 is 1 for shader model 2 and 3, where each
 * instruction gives its length. Gives 0 at the end, or -1 for an
 * instruction that is not correct. */
static int next_ins(const DWORD *tok, UINT *i, int sm2, int pixel, int ps14, DWORD *inst,
                    UINT *n) {
  for (;;) {
    int op, np;
    *inst = tok[(*i)++];
    op = (int)(*inst & 0xFFFF);
    if (op == SH_END)
      return 0;
    if (op == SH_COMMENT) {
      *i += (*inst >> 16) & 0x7FFF;
      continue;
    }
    np = sm2 ? (int)((*inst >> 24) & 15) : op_params(op, pixel, ps14);
    if (np < 0)
      return -1;
    *n = (UINT)np;
    *i += (UINT)np;
    return 1;
  }
}

/* Finds the input registers that the vertex shader tok reads (shader
 * model 1) or declares (dcl, shader model 2 and 3), and gives each one
 * an attribute in slot. Gives 0 when the shader has too many. */
static int map_inputs(const DWORD *tok, int sm2, signed char *slot) {
  uint32_t used = 0;
  UINT i = 1, n = 0, k;
  DWORD inst;
  int r;
  while ((r = next_ins(tok, &i, sm2, 0, 0, &inst, &n)) > 0) {
    const DWORD *p = tok + i - n;
    int op = (int)(inst & 0xFFFF);
    if (sm2 && op == SH_DCL && n >= 2 && reg_type(p[1]) == RT_INPUT && reg_num(p[1]) < 16)
      used |= 1u << reg_num(p[1]);
    /* The sources, and the input register of a dcl (shader model 1). */
    for (k = 1; !sm2 && k < n && op != SH_DEF; k++)
      if (reg_type(p[k]) == RT_INPUT && reg_num(p[k]) < 16)
        used |= 1u << reg_num(p[k]);
  }
  return r == 0 && assign_slots(used, slot);
}

/* Writes the ARB program of the shader tok with the key to a new text.
 * slot gives the attributes of the input registers of a vertex shader.
 * Gives NULL when the shader is not correct or there is no memory. */
static char *translate(const DWORD *tok, int pixel, const signed char *slot, uint32_t key,
                       DWORD *flags) {
  xlat x;
  sbuf out;
  memset(&x, 0, sizeof(x));
  memset(&out, 0, sizeof(out));
  x.pixel = pixel;
  x.key = key;
  x.slot = slot;
  if (!check_tokens(tok, pixel, &x.ver))
    return NULL;
  put(&x.pend, "");
  translate_body(&x, tok + 1);
  if (!x.fail)
    finish(&x, &out);
  free(x.head.p);
  free(x.body.p);
  free(x.pend.p);
  if (x.fail || x.head.err || x.body.err || x.pend.err || out.err) {
    free(out.p);
    return NULL;
  }
  if (flags)
    *flags = x.flags;
  return out.p;
}

/* ---- The shader objects ---- */

/* The number of programs that a shader keeps. */
#define SH_CACHE 8
/* The number of linked GLSL programs that softgfx keeps. */
#define LINK_CACHE 32

/* A shader: its tokens and its programs. */
struct d3dc_shader {
  int pixel;
  int glsl;             /* 1 for shader model 2 and 3 */
  DWORD *tok;
  UINT ntok;
  DWORD flags;
  sh_glsl_info info;    /* shader model 2 and 3 */
  signed char slot[16]; /* the attribute of each input register */
  struct {
    uint32_t key;
    GLuint prog;
  } cache[SH_CACHE];
  int ncache, next;   /* next: the entry that a new program replaces */
};

/* A linked GLSL program of a vertex shader and a pixel shader (either
 * can be NULL: then the stage uses an ARB program or the fixed
 * functions). */
typedef struct link_entry {
  d3dc_shader *vs, *ps;
  uint32_t vkey, pkey;
  unsigned long used; /* the time of the last use */
  d3dc_glsl_link link;
} link_entry;

static link_entry links[LINK_CACHE];
static unsigned long link_clock;

/* Compiles the GLSL shader of s with the key. Gives the shader object,
 * or 0. */
static GLuint compile_glsl(const d3dc_shader *s, uint32_t key) {
  char *text = sh_glsl_text(s->tok, s->pixel, s->slot, key, NULL);
  GLuint sh;
  GLint ok = 0;
  const GLchar *src = text;
  if (!text)
    return 0;
  sh = glCreateShader(s->pixel ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
  glShaderSource(sh, 1, &src, NULL);
  glCompileShader(sh);
  glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
  free(text);
  if (!ok) {
    glDeleteShader(sh);
    return 0;
  }
  return sh;
}

/* Deletes the programs of the entries of links that use s (all entries
 * for NULL). */
static void unlink_shader(const d3dc_shader *s) {
  sgl_context *cur = NULL;
  int i, switched = 0;
  for (i = 0; i < LINK_CACHE; i++) {
    link_entry *e = &links[i];
    if (!e->link.prog || (s && e->vs != s && e->ps != s))
      continue;
    if (!switched) {
      /* The programs are shared with the root context. */
      cur = sgl_get_current();
      sgl_make_current(d3d_gl_root());
      switched = 1;
    }
    glDeleteProgram(e->link.prog);
    memset(e, 0, sizeof(*e));
  }
  if (switched)
    sgl_make_current(cur);
}

/* Links the GLSL program of the vertex shader vs and the pixel shader
 * ps with their keys into e. Gives 0 when softgl does not accept it. */
static int link_glsl(link_entry *e) {
  GLuint prog = glCreateProgram(), v = 0, f = 0;
  GLint ok = 0;
  int i;
  char name[16];
  if (e->vs && !(v = compile_glsl(e->vs, e->vkey)))
    goto fail;
  if (e->ps && !(f = compile_glsl(e->ps, e->pkey)))
    goto fail;
  if (v) {
    glAttachShader(prog, v);
    for (i = 0; i < 16; i++)
      if (e->vs->slot[i] >= 0) {
        sprintf(name, "v%d", i);
        glBindAttribLocation(prog, (GLuint)e->vs->slot[i], name);
      }
  }
  if (f)
    glAttachShader(prog, f);
  glLinkProgram(prog);
  glGetProgramiv(prog, GL_LINK_STATUS, &ok);
  if (v)
    glDeleteShader(v);
  if (f)
    glDeleteShader(f);
  v = f = 0;
  if (!ok)
    goto fail;
  e->link.prog = prog;
  e->link.vc = glGetUniformLocation(prog, "vc");
  e->link.vi = glGetUniformLocation(prog, "vi");
  e->link.vb = glGetUniformLocation(prog, "vb");
  e->link.pc = glGetUniformLocation(prog, "pc");
  e->link.pi = glGetUniformLocation(prog, "pi");
  e->link.pb = glGetUniformLocation(prog, "pb");
  e->link.rth = glGetUniformLocation(prog, "d3d_rth");
  e->link.nvc = e->vs ? e->vs->info.nconsts : 0;
  e->link.npc = e->ps ? e->ps->info.nconsts : 0;
  /* The sampler s<n> reads the texture unit of d3dc_shader_unit. */
  glUseProgram(prog);
  for (i = 0; e->ps && i < 16; i++)
    if (e->ps->info.samplers & (1u << i)) {
      sprintf(name, "s%d", i);
      glUniform1i(glGetUniformLocation(prog, name), d3dc_shader_unit(e->ps, i));
    }
  glUseProgram(0);
  return 1;
fail:
  if (v)
    glDeleteShader(v);
  if (f)
    glDeleteShader(f);
  glDeleteProgram(prog);
  return 0;
}

/* Gives the linked GLSL program of the vertex shader vs and the pixel
 * shader ps (each NULL or a shader of shader model 2 or 3) with their
 * keys, or NULL when softgl does not accept it. The current context
 * must share its objects with the root context. */
const d3dc_glsl_link *d3dc_glsl_program(d3dc_shader *vs, uint32_t vkey, d3dc_shader *ps,
                                        uint32_t pkey) {
  link_entry *e = NULL;
  int i;
  if (vs && !vs->glsl)
    vs = NULL;
  if (ps && !ps->glsl)
    ps = NULL;
  if (!vs && !ps)
    return NULL;
  if (!vs)
    vkey = 0;
  if (!ps)
    pkey = 0;
  link_clock++;
  for (i = 0; i < LINK_CACHE; i++) {
    link_entry *c = &links[i];
    if (c->link.prog && c->vs == vs && c->ps == ps && c->vkey == vkey && c->pkey == pkey) {
      c->used = link_clock;
      return &c->link;
    }
    /* A free entry, or the entry of the oldest use. */
    if (!e || !c->link.prog || (e->link.prog && c->used < e->used))
      e = c;
  }
  if (e->link.prog) {
    sgl_context *cur = sgl_get_current();
    sgl_make_current(d3d_gl_root());
    glDeleteProgram(e->link.prog);
    sgl_make_current(cur);
  }
  memset(e, 0, sizeof(*e));
  e->vs = vs;
  e->ps = ps;
  e->vkey = vkey;
  e->pkey = pkey;
  e->used = link_clock;
  if (!link_glsl(e)) {
    memset(e, 0, sizeof(*e));
    return NULL;
  }
  return &e->link;
}

/* Gives the number of bits of m that are 1. */
static int bit_count(uint32_t m) {
  int n = 0;
  for (; m; m &= m - 1)
    n++;
  return n;
}

/* Gives the texture unit of the sampler n of the pixel shader ps. When
 * the shader uses only the samplers 0 to 7, sampler n uses unit n.
 * Otherwise the samplers that the shader uses get the units 0, 1, 2 and
 * on, in the order of their numbers. */
int d3dc_shader_unit(const d3dc_shader *ps, int n) {
  uint32_t used = ps && ps->glsl ? ps->info.samplers : 0;
  if (!(used & ~0xFFu))
    return n;
  return bit_count(used & ((1u << n) - 1));
}

/* Gives the samplers (bit n for the sampler n) that the GLSL pixel
 * shader ps reads, or 0. */
uint32_t d3dc_shader_samplers(const d3dc_shader *ps) {
  return ps && ps->glsl ? ps->info.samplers : 0;
}

/* Gives 1 for a shader of shader model 2 or 3 (a GLSL shader). */
int d3dc_shader_glsl(const d3dc_shader *s) {
  return s && s->glsl;
}

/* Makes a shader of the function func: a vertex shader (pixel 0) or a
 * pixel shader (pixel 1). */
HRESULT d3dc_shader_create(d3dc_device *d, const DWORD *func, int pixel, d3dc_shader **out) {
  d3dc_shader *s;
  UINT n;
  int ver, sm2;
  char *text;
  (void)d;
  if (!func || !out)
    return D3DC_INVALIDCALL;
  *out = NULL;
  sm2 = ((func[0] >> 8) & 0xFF) >= 2;
  n = sm2 ? sh_glsl_check(func, pixel) : check_tokens(func, pixel, &ver);
  if (!n)
    return D3DC_INVALIDCALL;
  s = (d3dc_shader *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->pixel = pixel;
  s->glsl = sm2;
  s->ntok = n;
  s->tok = (DWORD *)malloc(n * sizeof(DWORD));
  if (!s->tok) {
    free(s);
    return E_OUTOFMEMORY;
  }
  memcpy(s->tok, func, n * sizeof(DWORD));
  /* Translate one time to find the errors. */
  if (!pixel && !map_inputs(func, sm2, s->slot))
    text = NULL;
  else if (sm2)
    text = sh_glsl_text(func, pixel, s->slot, 0, &s->info);
  else
    text = translate(func, pixel, s->slot, 0, &s->flags);
  if (!text) {
    d3dc_shader_free(s);
    return D3DC_INVALIDCALL;
  }
  if (sm2)
    s->flags = s->info.flags;
  free(text);
  /* softgl has D3D_GL_STAGES texture units for the samplers. */
  if (bit_count(s->info.samplers) > D3D_GL_STAGES) {
    d3dc_shader_free(s);
    return D3DC_INVALIDCALL;
  }
  *out = s;
  return D3D_OK;
}

/* Frees a shader and its programs. */
void d3dc_shader_free(d3dc_shader *s) {
  int i;
  if (!s)
    return;
  if (s->glsl)
    unlink_shader(s);
  if (s->ncache) {
    /* The programs are shared with the root context. */
    sgl_context *cur = sgl_get_current();
    sgl_make_current(d3d_gl_root());
    for (i = 0; i < s->ncache; i++)
      glDeleteProgramsARB(1, &s->cache[i].prog);
    sgl_make_current(cur);
  }
  free(s->tok);
  free(s);
}

/* Gives the tokens of a shader and their size in bytes. */
const DWORD *d3dc_shader_func(const d3dc_shader *s, UINT *bytes) {
  if (bytes)
    *bytes = s->ntok * sizeof(DWORD);
  return s->tok;
}

/* Gives the D3DC_SH_ flags of a shader. */
DWORD d3dc_shader_flags(const d3dc_shader *s) {
  return s->flags;
}

/* Gives the ARB program of a shader of shader model 1 for the key, or 0
 * when softgl does not accept it. The current context must share its
 * objects with the root context. */
unsigned d3dc_shader_program(d3dc_shader *s, uint32_t key) {
  GLenum target = s->pixel ? GL_FRAGMENT_PROGRAM_ARB : GL_VERTEX_PROGRAM_ARB;
  GLuint prog;
  GLint err = -1;
  char *text;
  int i;
  if (s->glsl)
    return 0;
  for (i = 0; i < s->ncache; i++)
    if (s->cache[i].key == key)
      return s->cache[i].prog;
  text = translate(s->tok, s->pixel, s->slot, key, NULL);
  if (!text)
    return 0;
  glGenProgramsARB(1, &prog);
  glBindProgramARB(target, prog);
  glProgramStringARB(target, GL_PROGRAM_FORMAT_ASCII_ARB, (GLsizei)strlen(text), text);
  glGetIntegerv(GL_PROGRAM_ERROR_POSITION_ARB, &err);
  free(text);
  if (err != -1) {
    glDeleteProgramsARB(1, &prog);
    return 0;
  }
  if (s->ncache < SH_CACHE) {
    i = s->ncache++;
  } else {
    i = s->next;
    s->next = (s->next + 1) % SH_CACHE;
    glDeleteProgramsARB(1, &s->cache[i].prog);
  }
  s->cache[i].key = key;
  s->cache[i].prog = prog;
  return prog;
}

/* Writes the program of a shader for the key to a new text: an ARB
 * program, or a GLSL shader for shader model 2 and 3 (for the tests and
 * the tools). Gives NULL when the shader is not correct. */
char *d3dc_shader_text(const d3dc_shader *s, uint32_t key) {
  if (s->glsl)
    return sh_glsl_text(s->tok, s->pixel, s->slot, key, NULL);
  return translate(s->tok, s->pixel, s->slot, key, NULL);
}

/* Gives the softgl attribute of the input register reg of a vertex
 * shader, or -1 when the shader does not read it. */
int d3dc_shader_input(const d3dc_shader *s, int reg) {
  return reg >= 0 && reg < 16 && !s->pixel ? s->slot[reg] : -1;
}

/* Gives the input register of a vertex shader that a dcl instruction
 * (Direct3D 9) gives the usage and the usage index, or -1. */
int d3dc_shader_dcl(const d3dc_shader *s, int usage, int index) {
  UINT i = 1, n = 0;
  DWORD inst;
  if (s->pixel)
    return -1;
  while (next_ins(s->tok, &i, s->glsl, 0, 0, &inst, &n) > 0) {
    const DWORD *p = s->tok + i - n;
    /* dcl: the usage token (usage in bits 0 to 4, index in bits 16 to
     * 19), then the input register. */
    if ((inst & 0xFFFF) == SH_DCL && n >= 2 && reg_type(p[1]) == RT_INPUT &&
        (int)(p[0] & 0x1F) == usage && (int)((p[0] >> 16) & 0xF) == index)
      return reg_num(p[1]);
  }
  return -1;
}
