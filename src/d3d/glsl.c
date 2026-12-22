/* glsl.c - the shaders of shader model 2 and 3 of Direct3D 9 in
 * softgfx.
 *
 * softgfx changes a vertex shader (vs_2_0, vs_2_x, vs_3_0) or a pixel
 * shader (ps_2_0, ps_2_x, ps_3_0) into a GLSL 1.10 shader. softgl
 * compiles it. GLSL has the loops, the branches and the subroutines of
 * these shader models; the ARB programs of shader.c do not.
 *
 * The registers become global variables: r0 to r31, a0 (ivec4), aL
 * (int) and p0 (bvec4). The constants are uniform arrays: vc, vi and vb
 * for the vertex shader, pc, pi and pb for the pixel shader. A constant
 * that the shader defines (def, defi, defb) is a GLSL constant. The
 * instructions go into d3d_main; the subroutines (label) are functions.
 * main calls d3d_main, then writes the outputs to the GL outputs.
 *
 * The inputs and the outputs connect by their usage (dcl):
 * TEXCOORD0 to 7 are gl_TexCoord, COLOR0 and 1 are the primary and
 * secondary colors, FOG is gl_FogFragCoord. The other usages are
 * varyings with the name d3d_u<usage>_<index>. Thus a shader of shader
 * model 2 or 3 also works with a shader of shader model 1 and with the
 * fixed function pipeline. Refer to docs/shaders.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shader_int.h"

/* The fields of the tokens of shader model 2 and 3. */
#define TOK_LEN(t) (((t) >> 24) & 15)      /* the parameter tokens of an instruction */
#define TOK_CTRL(t) (((t) >> 16) & 0xFF)   /* the control of an instruction */
#define TOK_PRED 0x10000000UL              /* a predicated instruction */
#define TOK_REL 0x2000UL                   /* relative address of a parameter */
#define TOK_SAT 0x00100000UL               /* the saturate modifier of a destination */
#define TOK_MASK(t) ((int)(((t) >> 16) & 15)) /* the write mask of a destination */
#define TOK_MOD(t) ((int)(((t) >> 24) & 15))  /* the modifier of a source */

/* The source modifiers of shader model 2 and 3. */
#define MOD_NONE 0
#define MOD_NEG 1
#define MOD_ABS 11
#define MOD_ABSNEG 12
#define MOD_NOT 13

/* The usages of dcl (D3DDECLUSAGE). */
#define U_POSITION 0
#define U_PSIZE 4
#define U_TEXCOORD 5
#define U_COLOR 10
#define U_FOG 11

/* The texture types of a sampler dcl. */
#define TT_2D 2
#define TT_CUBE 3
#define TT_VOLUME 4

/* The limits of the registers. */
#define MAX_TEMPS 32
#define MAX_OUT 12
#define MAX_LABELS 2048
#define MAX_DEPTH 24

/* The size of the text of an expression. */
#define EXPR_LEN 1280

/* The kinds of the blocks. */
enum { B_IF, B_REP, B_LOOP };

/* The state of a translation. */
typedef struct gx {
  sbuf head, body;
  int pixel;
  int major, minor;
  uint32_t key;
  const signed char *slot;
  int fail;
  int depth;          /* the depth of the blocks (if, loops) */
  int block[MAX_DEPTH], block_loop[MAX_DEPTH]; /* the kind (B_) and loop number of each */
  int in_func;        /* 1 in a subroutine, 2 in d3d_main, 0 after a ret */
  int loops;          /* the number of loops, for the names of the counters */
  uint32_t temps;     /* the temporary registers that the shader uses */
  int nconsts;        /* the float constants of the uniform array */
  int rel_consts;     /* 1 when a source has a relative address to a constant */
  int ints, bools;
  int def[256];       /* 1 for a float constant of a def */
  int defi[16], defb[16];
  /* The declared inputs and outputs: usage * 16 + index + 1, or 0. */
  int in_use[16], out_use[MAX_OUT];
  uint32_t in_dcl, out_written;
  int samp_type[16];  /* the texture type of each sampler, or 0 */
  int pos_used, face_used, a0_used, al_used, p0_used, depth_written;
  int colors;         /* 1 + the last color output (oC#) that the shader writes */
  int oPts, oFog;     /* 1 when the shader writes them */
  DWORD flags;        /* D3DC_SH_ */
  uint32_t oT;        /* vs_2_x: the texture coordinates that the shader writes */
  int oD[2];
  unsigned char labels[MAX_LABELS / 8], called[MAX_LABELS / 8];
} gx;

/* ---- Text ---- */

/* Gives the name of component c (0 to 3). */
static char comp(int c) {
  return "xyzw"[c & 3];
}

/* Writes the float v as a GLSL literal to out. */
static void flt(float v, char *out) {
  if (v != v) {
    strcpy(out, "0.0");
  } else if (v > 3.4e38f || v < -3.4e38f) {
    strcpy(out, v > 0 ? "3.4e38" : "-3.4e38");
  } else {
    sprintf(out, "%.9g", v);
    if (!strpbrk(out, ".e"))
      strcat(out, ".0");
  }
}

/* Writes the swizzle of the source token t to out ("" for none). */
static void swizzle(DWORD t, char *out) {
  int c[4], i;
  for (i = 0; i < 4; i++)
    c[i] = (int)((t >> (16 + 2 * i)) & 3);
  out[0] = 0;
  if (c[0] == 0 && c[1] == 1 && c[2] == 2 && c[3] == 3)
    return;
  out[0] = '.';
  for (i = 0; i < 4; i++)
    out[1 + i] = comp(c[i]);
  out[5] = 0;
}

/* Writes the write mask m (1 to 15) to out ("" for all). */
static void mask_text(int m, char *out) {
  int i, n = 0;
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

/* Gives the GLSL comparison of the control c of ifc, breakc and setp. */
static const char *cmp_op(gx *x, int c) {
  static const char *const op[8] = {NULL, ">", "==", ">=", "<", "!=", "<=", NULL};
  if (!op[c & 7])
    x->fail = 1;
  return op[c & 7] ? op[c & 7] : "==";
}

/* Gives the GLSL vector comparison function of the control c of setp. */
static const char *cmp_func(gx *x, int c) {
  static const char *const f[8] = {NULL,       "greaterThan", "equal",          "greaterThanEqual",
                                   "lessThan", "notEqual",    "lessThanEqual", NULL};
  if (!f[c & 7])
    x->fail = 1;
  return f[c & 7] ? f[c & 7] : "equal";
}

/* ---- Inputs and outputs ---- */

/* Writes the GLSL name of the value of the usage u and the index n to
 * out: a built-in variable or a varying. Gives 1 for gl_FogFragCoord
 * (a float). out of a vertex shader is an output. */
static int semantic(const gx *x, int u, int n, char *out) {
  if (u == U_TEXCOORD && n < 8) {
    sprintf(out, "gl_TexCoord[%d]", n);
  } else if (u == U_COLOR && n < 2) {
    if (x->pixel)
      strcpy(out, n ? "gl_SecondaryColor" : "gl_Color");
    else
      strcpy(out, n ? "gl_FrontSecondaryColor" : "gl_FrontColor");
  } else if (u == U_FOG && n == 0) {
    strcpy(out, "gl_FogFragCoord");
    return 1;
  } else {
    sprintf(out, "d3d_u%d_%d", u, n);
  }
  return 0;
}

/* Gives 1 when the value of semantic() is a varying that the shader
 * must declare. */
static int is_varying(int u, int n) {
  return !((u == U_TEXCOORD && n < 8) || (u == U_COLOR && n < 2) || (u == U_FOG && n == 0));
}

/* ---- Registers ---- */

/* Writes the index of a relative address (the token after a source) to
 * out: a0.c or aL. */
static void rel_index(gx *x, DWORD a, char *out) {
  int type = reg_type(a);
  if (type == RT_ADDR && !x->pixel) {
    x->a0_used = 1;
    sprintf(out, "a0.%c", comp((int)(a >> 16)));
  } else if (type == RT_LOOP) {
    x->al_used = 1;
    strcpy(out, "aL");
  } else {
    x->fail = 1;
    strcpy(out, "0");
  }
}

/* Writes the name of the register of the source token t (rel: its
 * relative address token, or 0) to out, without swizzle and modifier. */
static void src_reg(gx *x, DWORD t, DWORD rel, char *out) {
  int type = reg_type(t), n = reg_num(t);
  char idx[16];
  out[0] = 0;
  switch (type) {
  case RT_TEMP:
    if (n < MAX_TEMPS) {
      x->temps |= 1u << n;
      sprintf(out, "r%d", n);
      return;
    }
    break;
  case RT_INPUT:
    if (n >= 16 || (t & TOK_REL))
      break;
    if (!x->pixel) {
      if (x->slot[n] < 0)
        break;
      sprintf(out, "v%d", n);
      return;
    }
    if (x->major < 3) {
      if (n < 2) {
        strcpy(out, n ? "gl_SecondaryColor" : "gl_Color");
        return;
      }
      break;
    }
    if (x->in_use[n]) {
      int u = (x->in_use[n] - 1) >> 4, i = (x->in_use[n] - 1) & 15;
      if (semantic(x, u, i, out)) {
        strcpy(out, "vec4(gl_FogFragCoord)");
      }
      return;
    }
    break;
  case RT_CONST:
    if (n >= (x->pixel ? 224 : 256))
      break;
    if (t & TOK_REL) {
      rel_index(x, rel, idx);
      x->rel_consts = 1;
      sprintf(out, "%sc[%s + %d]", x->pixel ? "p" : "v", idx, n);
    } else if (x->def[n]) {
      sprintf(out, "k%d", n);
    } else {
      if (n + 1 > x->nconsts)
        x->nconsts = n + 1;
      sprintf(out, "%sc[%d]", x->pixel ? "p" : "v", n);
    }
    return;
  case RT_TEXTURE: /* ps: t0 to t7 of ps_2_0 and ps_2_x */
    if (x->pixel && x->major < 3 && n < 8) {
      sprintf(out, "gl_TexCoord[%d]", n);
      return;
    }
    break;
  case RT_MISC:
    if (x->pixel && x->major >= 3 && n == 0) {
      x->pos_used = 1;
      strcpy(out, "vPos");
      return;
    }
    if (x->pixel && x->major >= 3 && n == 1) {
      x->face_used = 1;
      strcpy(out, "vFace");
      return;
    }
    break;
  case RT_LOOP:
    x->al_used = 1;
    strcpy(out, "vec4(float(aL))");
    return;
  }
  x->fail = 1;
  strcpy(out, "vec4(0.0)");
}

/* Writes the source token t (rel: its relative address token) with its
 * swizzle and modifier to out: a vec4 expression. */
static void src(gx *x, DWORD t, DWORD rel, char *out) {
  char name[64], swz[8];
  src_reg(x, t, rel, name);
  swizzle(t, swz);
  switch (TOK_MOD(t)) {
  case MOD_NONE:
    sprintf(out, "%s%s", name, swz);
    return;
  case MOD_NEG:
    sprintf(out, "(-%s%s)", name, swz);
    return;
  case MOD_ABS:
    sprintf(out, "abs(%s%s)", name, swz);
    return;
  case MOD_ABSNEG:
    sprintf(out, "(-abs(%s%s))", name, swz);
    return;
  default:
    x->fail = 1;
    strcpy(out, "vec4(0.0)");
    return;
  }
}

/* Writes the scalar of the source token t (the component of the last
 * place of its swizzle, as Direct3D asks for a replicate swizzle) to
 * out: a float expression. */
static void src_scalar(gx *x, DWORD t, DWORD rel, char *out) {
  char v[96];
  DWORD w = (t & ~0x00FF0000UL) | ((DWORD)((t >> 22) & 3) * 0x550000UL);
  src(x, w, rel, v);
  sprintf(out, "(%s).x", v);
}

/* Writes the integer constant of the source token t (i#) to out: an
 * ivec4 expression. */
static void src_int(gx *x, DWORD t, char *out) {
  int n = reg_num(t);
  if (reg_type(t) != RT_CONSTINT || n >= 16) {
    x->fail = 1;
    strcpy(out, "ivec4(0)");
    return;
  }
  if (x->defi[n]) {
    sprintf(out, "ki%d", n);
  } else {
    x->ints = 1;
    sprintf(out, "%si[%d]", x->pixel ? "p" : "v", n);
  }
}

/* Writes the condition of the source token t of if, callnz and breakp
 * (a boolean constant, or a component of p0 with NOT) to out. */
static void src_bool(gx *x, DWORD t, char *out) {
  int n = reg_num(t), type = reg_type(t);
  const char *not = TOK_MOD(t) == MOD_NOT ? "!" : "";
  if (type == RT_CONSTBOOL && n < 16) {
    if (x->defb[n]) {
      sprintf(out, "%skb%d", not, n);
    } else {
      x->bools = 1;
      sprintf(out, "%s%sb[%d]", not, x->pixel ? "p" : "v", n);
    }
  } else if (type == RT_PREDICATE && n == 0) {
    x->p0_used = 1;
    sprintf(out, "%sp0.%c", not, comp((int)(t >> 16)));
  } else {
    x->fail = 1;
    strcpy(out, "false");
  }
}

/* Writes the name of the register of the destination token t to out.
 * Gives the write mask (0 for an a0 or p0 destination with all
 * components). */
static void dst_reg(gx *x, DWORD t, char *out) {
  int type = reg_type(t), n = reg_num(t);
  if (t & TOK_REL) {
    x->fail = 1;
    strcpy(out, "r0");
    return;
  }
  switch (type) {
  case RT_TEMP:
    if (n < MAX_TEMPS) {
      x->temps |= 1u << n;
      sprintf(out, "r%d", n);
      return;
    }
    break;
  case RT_ADDR:
    if (!x->pixel && n == 0) {
      x->a0_used = 1;
      strcpy(out, "a0");
      return;
    }
    break;
  case RT_PREDICATE:
    if (n == 0) {
      x->p0_used = 1;
      strcpy(out, "p0");
      return;
    }
    break;
  case RT_RASTOUT:
    if (!x->pixel && x->major < 3 && n <= 2) {
      static const char *const ras[3] = {"oPos", "oFog", "oPts"};
      if (n == 1)
        x->oFog = 1;
      if (n == 2)
        x->oPts = 1;
      strcpy(out, ras[n]);
      return;
    }
    break;
  case RT_ATTROUT:
    if (!x->pixel && x->major < 3 && n < 2) {
      x->oD[n] = 1;
      sprintf(out, "oD%d", n);
      return;
    }
    break;
  case RT_TEXCRDOUT: /* oT0 to oT7 of vs_2_x, o0 to o11 of vs_3_0 */
    if (!x->pixel && x->major < 3 && n < 8) {
      x->oT |= 1u << n;
      sprintf(out, "oT%d", n);
      return;
    }
    if (!x->pixel && x->major >= 3 && n < MAX_OUT && x->out_use[n]) {
      x->out_written |= 1u << n;
      sprintf(out, "o%d", n);
      return;
    }
    break;
  case RT_COLOROUT: /* oC0 to oC3: the render targets */
    if (x->pixel && n < 4) {
      if (n + 1 > x->colors)
        x->colors = n + 1;
      sprintf(out, "oC%d", n);
      return;
    }
    break;
  case RT_DEPTHOUT:
    if (x->pixel && n == 0) {
      x->depth_written = 1;
      strcpy(out, "oDepth");
      return;
    }
    break;
  }
  x->fail = 1;
  strcpy(out, "r0");
}

/* Writes the vec4 expression e to the destination token t: with its
 * write mask, the saturate modifier and the predicate pred (the
 * predicate token, or 0). */
static void write_dst(gx *x, DWORD t, DWORD pred, const char *e) {
  char d[32], m[8];
  int mask = TOK_MASK(t), c;
  const char *sat0 = (t & TOK_SAT) ? "clamp(" : "", *sat1 = (t & TOK_SAT) ? ", 0.0, 1.0)" : "";
  dst_reg(x, t, d);
  if (!mask)
    mask = 15;
  if (!pred) {
    mask_text(mask, m);
    put(&x->body, "%s%s = (%s%s%s)%s;\n", d, m, sat0, e, sat1, m);
    return;
  }
  put(&x->body, "d3d_t = %s%s%s;\n", sat0, e, sat1);
  for (c = 0; c < 4; c++) {
    if (!(mask & (1 << c)))
      continue;
    x->p0_used = 1;
    put(&x->body, "if (%sp0.%c) %s.%c = d3d_t.%c;\n", TOK_MOD(pred) == MOD_NOT ? "!" : "",
        comp((int)(pred >> (16 + 2 * c))), d, comp(c), comp(c));
  }
}

/* ---- Instructions ---- */

/* The parameters of an instruction: the tokens, and the relative
 * address token of each source (0 for none). */
typedef struct gins {
  int op, ctrl;
  DWORD dst, pred;
  DWORD s[4], rel[4];
  int ns;
} gins;

/* Gives 1 when the instruction op has a destination parameter. */
static int has_dst(int op) {
  switch (op) {
  case SH_NOP:
  case SH_CALL:
  case SH_CALLNZ:
  case SH_LOOP:
  case SH_RET:
  case SH_ENDLOOP:
  case SH_LABEL:
  case SH_REP:
  case SH_ENDREP:
  case SH_IF:
  case SH_IFC:
  case SH_ELSE:
  case SH_ENDIF:
  case SH_BREAK:
  case SH_BREAKC:
  case SH_BREAKP:
    return 0;
  default:
    return 1;
  }
}

/* Reads the parameters of the instruction inst at p (n tokens) into g.
 * Gives 0 when they are not correct. */
static int read_ins(DWORD inst, const DWORD *p, UINT n, gins *g) {
  UINT i = 0;
  memset(g, 0, sizeof(*g));
  g->op = (int)(inst & 0xFFFF);
  g->ctrl = (int)TOK_CTRL(inst);
  if (has_dst(g->op)) {
    if (i >= n)
      return 0;
    g->dst = p[i++];
    if (g->dst & TOK_REL)
      return 0;
  }
  if (inst & TOK_PRED) {
    if (i >= n)
      return 0;
    g->pred = p[i++];
  }
  while (i < n) {
    if (g->ns >= 4)
      return 0;
    g->s[g->ns] = p[i++];
    if (g->s[g->ns] & TOK_REL) {
      if (i >= n)
        return 0;
      g->rel[g->ns] = p[i++];
    }
    g->ns++;
  }
  return 1;
}

/* Translates a dcl instruction: an input, an output or a sampler. */
static void op_dcl(gx *x, const DWORD *p) {
  DWORD u = p[0], d = p[1];
  int type = reg_type(d), n = reg_num(d), usage = (int)(u & 31), index = (int)((u >> 16) & 15);
  switch (type) {
  case RT_SAMPLER: {
    int tt = (int)((u >> 27) & 15);
    if (n >= 16 || (tt != TT_2D && tt != TT_CUBE && tt != TT_VOLUME) || !x->pixel)
      x->fail = 1;
    else
      x->samp_type[n] = tt;
    return;
  }
  case RT_INPUT:
    if (n >= 16) {
      x->fail = 1;
    } else {
      x->in_dcl |= 1u << n;
      if (x->pixel && x->major >= 3)
        x->in_use[n] = usage * 16 + index + 1;
    }
    return;
  case RT_TEXTURE: /* dcl t# of ps_2_0 */
    if (!x->pixel || n >= 8)
      x->fail = 1;
    return;
  case RT_TEXCRDOUT: /* the outputs of vs_3_0 */
    if (x->pixel || x->major < 3 || n >= MAX_OUT)
      x->fail = 1;
    else
      x->out_use[n] = usage * 16 + index + 1;
    return;
  case RT_MISC:
    if (!x->pixel || x->major < 3 || n > 1)
      x->fail = 1;
    return;
  default:
    x->fail = 1;
    return;
  }
}

/* Translates def, defi and defb: a constant of the shader. */
static void op_def(gx *x, int op, const DWORD *p) {
  int n = reg_num(p[0]), type = reg_type(p[0]);
  if (op == SH_DEF) {
    float f[4];
    char v[4][24];
    int i;
    if (type != RT_CONST || n >= 256) {
      x->fail = 1;
      return;
    }
    memcpy(f, p + 1, sizeof(f));
    for (i = 0; i < 4; i++)
      flt(f[i], v[i]);
    x->def[n] = 1;
    put(&x->head, "const vec4 k%d = vec4(%s, %s, %s, %s);\n", n, v[0], v[1], v[2], v[3]);
  } else if (op == SH_DEFI) {
    if (type != RT_CONSTINT || n >= 16) {
      x->fail = 1;
      return;
    }
    x->defi[n] = 1;
    put(&x->head, "const ivec4 ki%d = ivec4(%d, %d, %d, %d);\n", n, (int)p[1], (int)p[2],
        (int)p[3], (int)p[4]);
  } else {
    if (type != RT_CONSTBOOL || n >= 16) {
      x->fail = 1;
      return;
    }
    x->defb[n] = 1;
    put(&x->head, "const bool kb%d = %s;\n", n, p[1] ? "true" : "false");
  }
}

/* Translates texld, texldp, texldb, texldl and texldd. */
static void op_tex(gx *x, const gins *g) {
  char c[96], e[EXPR_LEN], swz[8];
  int n, tt;
  const char *f;
  if (!x->pixel || g->ns < 2 || reg_type(g->s[1]) != RT_SAMPLER || reg_num(g->s[1]) >= 16) {
    x->fail = 1;
    return;
  }
  n = reg_num(g->s[1]);
  tt = x->samp_type[n];
  if (!tt) {
    x->fail = 1;
    return;
  }
  src(x, g->s[0], g->rel[0], c);
  f = tt == TT_CUBE ? "textureCube" : tt == TT_VOLUME ? "texture3D" : "texture2D";
  {
    const char *sw = tt == TT_2D ? "xy" : "xyz";
    if (g->op == SH_TEXLDL)
      sprintf(e, "%sLod(s%d, (%s).%s, (%s).w)", f, n, c, sw, c);
    else if (g->op == SH_TEX && g->ctrl == 1 && tt != TT_CUBE)
      sprintf(e, "%sProj(s%d, %s)", f, n, c);
    else if (g->op == SH_TEX && g->ctrl == 1)
      sprintf(e, "%s(s%d, (%s).xyz / (%s).w)", f, n, c, c);
    else if (g->op == SH_TEX && g->ctrl == 2)
      sprintf(e, "%s(s%d, (%s).%s, (%s).w)", f, n, c, sw, c);
    else
      sprintf(e, "%s(s%d, (%s).%s)", f, n, c, sw); /* texld; texldd without gradients */
  }
  /* ps_2_x and ps_3_0 can swizzle the sampler. */
  swizzle(g->s[1], swz);
  strcat(e, swz);
  write_dst(x, g->dst, g->pred, e);
}

/* Translates the matrix instructions m4x4 to m3x2: dot products with
 * the rows of consecutive registers. */
static void op_matrix(gx *x, const gins *g) {
  static const char cols[5] = {4, 4, 3, 3, 3}, rows[5] = {4, 3, 4, 3, 2};
  int k = g->op - SH_M4x4, r;
  char a[96], row[96], e[EXPR_LEN];
  const char *sw = cols[k] == 4 ? "" : ".xyz";
  if (g->ns < 2) {
    x->fail = 1;
    return;
  }
  src(x, g->s[0], g->rel[0], a);
  strcpy(e, "vec4(");
  for (r = 0; r < 4; r++) {
    char part[256];
    if (r < rows[k]) {
      src(x, (g->s[1] & ~0x7FFUL) | (DWORD)(reg_num(g->s[1]) + r), g->rel[1], row);
      sprintf(part, "dot((%s)%s, (%s)%s)", a, sw, row, sw);
    } else {
      strcpy(part, "0.0");
    }
    strcat(e, part);
    strcat(e, r < 3 ? ", " : ")");
  }
  write_dst(x, g->dst, g->pred, e);
}

/* Translates an arithmetic instruction. */
static void op_arith(gx *x, const gins *g) {
  char s[4][128], e[EXPR_LEN];
  int i;
  for (i = 0; i < g->ns && i < 3; i++)
    src(x, g->s[i], g->rel[i], s[i]);
  switch (g->op) {
  case SH_MOV:
    strcpy(e, s[0]);
    break;
  case SH_ADD:
    sprintf(e, "%s + %s", s[0], s[1]);
    break;
  case SH_SUB:
    sprintf(e, "%s - %s", s[0], s[1]);
    break;
  case SH_MUL:
    sprintf(e, "%s * %s", s[0], s[1]);
    break;
  case SH_MAD:
    sprintf(e, "%s * %s + %s", s[0], s[1], s[2]);
    break;
  case SH_DP3:
    sprintf(e, "vec4(dot((%s).xyz, (%s).xyz))", s[0], s[1]);
    break;
  case SH_DP4:
    sprintf(e, "vec4(dot(%s, %s))", s[0], s[1]);
    break;
  case SH_DP2ADD: {
    char c[160];
    src_scalar(x, g->s[2], g->rel[2], c);
    sprintf(e, "vec4(dot((%s).xy, (%s).xy) + %s)", s[0], s[1], c);
    break;
  }
  case SH_MIN:
    sprintf(e, "min(%s, %s)", s[0], s[1]);
    break;
  case SH_MAX:
    sprintf(e, "max(%s, %s)", s[0], s[1]);
    break;
  case SH_SLT:
    sprintf(e, "vec4(lessThan(%s, %s))", s[0], s[1]);
    break;
  case SH_SGE:
    sprintf(e, "vec4(greaterThanEqual(%s, %s))", s[0], s[1]);
    break;
  case SH_FRC:
    sprintf(e, "fract(%s)", s[0]);
    break;
  case SH_ABS:
    sprintf(e, "abs(%s)", s[0]);
    break;
  case SH_SGN:
    sprintf(e, "sign(%s)", s[0]);
    break;
  case SH_LRP:
    sprintf(e, "mix(%s, %s, %s)", s[2], s[1], s[0]);
    break;
  case SH_CMP:
    sprintf(e, "d3d_cmp(%s, %s, %s)", s[0], s[1], s[2]);
    break;
  case SH_CND:
    sprintf(e, "d3d_cmp(vec4(0.5) - %s, %s, %s)", s[0], s[2], s[1]);
    break;
  case SH_NRM:
    sprintf(e, "%s * inversesqrt(dot((%s).xyz, (%s).xyz))", s[0], s[0], s[0]);
    break;
  case SH_CRS:
    sprintf(e, "vec4(cross((%s).xyz, (%s).xyz), 0.0)", s[0], s[1]);
    break;
  case SH_LIT:
    sprintf(e, "d3d_lit(%s)", s[0]);
    break;
  case SH_DST:
    sprintf(e, "vec4(1.0, (%s).y * (%s).y, (%s).z, (%s).w)", s[0], s[1], s[0], s[1]);
    break;
  case SH_DSX:
    sprintf(e, "dFdx(%s)", s[0]);
    break;
  case SH_DSY:
    /* The y of Direct3D goes down the screen. */
    sprintf(e, "(-dFdy(%s))", s[0]);
    break;
  case SH_RCP:
  case SH_RSQ:
  case SH_EXP:
  case SH_EXPP:
  case SH_LOG:
  case SH_LOGP:
  case SH_SINCOS: {
    char c[160];
    src_scalar(x, g->s[0], g->rel[0], c);
    switch (g->op) {
    case SH_RCP:
      sprintf(e, "vec4(1.0 / %s)", c);
      break;
    case SH_RSQ:
      sprintf(e, "vec4(inversesqrt(abs(%s)))", c);
      break;
    case SH_EXP:
    case SH_EXPP:
      sprintf(e, "vec4(exp2(%s))", c);
      break;
    case SH_LOG:
    case SH_LOGP:
      sprintf(e, "vec4(log2(abs(%s)))", c);
      break;
    default:
      sprintf(e, "vec4(cos(%s), sin(%s), 0.0, 0.0)", c, c);
      break;
    }
    break;
  }
  case SH_POW: {
    char a[160], b[160];
    src_scalar(x, g->s[0], g->rel[0], a);
    src_scalar(x, g->s[1], g->rel[1], b);
    sprintf(e, "vec4(pow(abs(%s), %s))", a, b);
    break;
  }
  default:
    x->fail = 1;
    return;
  }
  write_dst(x, g->dst, g->pred, e);
}

/* Opens a block of the kind k (B_) with the loop number n. */
static void open_block(gx *x, int k, int n) {
  if (x->depth >= MAX_DEPTH) {
    x->fail = 1;
    return;
  }
  x->block[x->depth] = k;
  x->block_loop[x->depth++] = n;
}

/* Closes a block of the kind k. Gives its loop number. */
static int close_block(gx *x, int k) {
  if (x->depth <= 0 || x->block[x->depth - 1] != k) {
    x->fail = 1;
    return 0;
  }
  return x->block_loop[--x->depth];
}

/* Starts d3d_main, or the subroutine of a label. */
static void start_func(gx *x, int label) {
  if (label < 0) {
    put(&x->body, "void d3d_main() {\n");
    x->in_func = 2;
  } else {
    put(&x->body, "void l%d() {\n", label);
    x->in_func = 1;
  }
}

/* Translates a flow control instruction. */
static void op_flow(gx *x, const gins *g) {
  char a[320], b[160];
  int n;
  switch (g->op) {
  case SH_REP:
    src_int(x, g->s[0], a);
    n = x->loops++;
    put(&x->body, "for (int n%d = 0; n%d < (%s).x; n%d++) {\n", n, n, a, n);
    open_block(x, B_REP, n);
    break;
  case SH_LOOP:
    /* loop aL, i#: i.x iterations, aL from i.y in steps of i.z. */
    if (g->ns < 2 || reg_type(g->s[0]) != RT_LOOP) {
      x->fail = 1;
      return;
    }
    src_int(x, g->s[1], a);
    n = x->loops++;
    x->al_used = 1;
    put(&x->body, "{\nint aL%d = aL;\nfor (int n%d = 0; n%d < (%s).x; n%d++) {\n", n, n, n, a, n);
    put(&x->body, "aL = (%s).y + n%d * (%s).z;\n", a, n, a);
    open_block(x, B_LOOP, n);
    break;
  case SH_ENDREP:
    close_block(x, B_REP);
    put(&x->body, "}\n");
    break;
  case SH_ENDLOOP:
    /* The loop gives back aL of the loop around it. */
    n = close_block(x, B_LOOP);
    put(&x->body, "}\naL = aL%d;\n}\n", n);
    break;
  case SH_IF:
    src_bool(x, g->s[0], a);
    put(&x->body, "if (%s) {\n", a);
    open_block(x, B_IF, 0);
    break;
  case SH_IFC:
  case SH_BREAKC:
    if (g->ns < 2) {
      x->fail = 1;
      return;
    }
    {
      char s0[128], s1[128];
      src(x, g->s[0], g->rel[0], s0);
      src(x, g->s[1], g->rel[1], s1);
      sprintf(a, "(%s).x %s (%s).x", s0, cmp_op(x, g->ctrl), s1);
    }
    if (g->op == SH_IFC) {
      put(&x->body, "if (%s) {\n", a);
      open_block(x, B_IF, 0);
    } else {
      put(&x->body, "if (%s) break;\n", a);
    }
    break;
  case SH_ELSE:
    if (!x->depth || x->block[x->depth - 1] != B_IF)
      x->fail = 1;
    put(&x->body, "} else {\n");
    break;
  case SH_ENDIF:
    close_block(x, B_IF);
    put(&x->body, "}\n");
    break;
  case SH_BREAK:
    put(&x->body, "break;\n");
    break;
  case SH_BREAKP:
    src_bool(x, g->s[0], a);
    put(&x->body, "if (%s) break;\n", a);
    break;
  case SH_CALL:
  case SH_CALLNZ:
    if (reg_type(g->s[0]) != RT_LABEL || reg_num(g->s[0]) >= MAX_LABELS) {
      x->fail = 1;
      return;
    }
    n = reg_num(g->s[0]);
    if (g->op == SH_CALLNZ) {
      if (g->ns < 2) {
        x->fail = 1;
        return;
      }
      src_bool(x, g->s[1], b);
      put(&x->body, "if (%s) ", b);
    }
    put(&x->body, "l%d();\n", n);
    x->called[n >> 3] |= (unsigned char)(1 << (n & 7));
    break;
  case SH_LABEL:
    if (reg_type(g->s[0]) != RT_LABEL || reg_num(g->s[0]) >= MAX_LABELS || x->depth) {
      x->fail = 1;
      return;
    }
    if (x->in_func)
      put(&x->body, "}\n");
    n = reg_num(g->s[0]);
    if (x->labels[n >> 3] & (1 << (n & 7)))
      x->fail = 1;
    x->labels[n >> 3] |= (unsigned char)(1 << (n & 7));
    start_func(x, n);
    break;
  case SH_RET:
    if (x->depth) {
      put(&x->body, "return;\n");
    } else if (x->in_func) {
      put(&x->body, "}\n");
      x->in_func = 0;
    }
    break;
  default:
    x->fail = 1;
    break;
  }
}

/* Translates the setp instruction: a comparison into p0. */
static void op_setp(gx *x, const gins *g) {
  char s0[128], s1[128], m[8];
  int mask = TOK_MASK(g->dst);
  if (reg_type(g->dst) != RT_PREDICATE || g->ns < 2) {
    x->fail = 1;
    return;
  }
  src(x, g->s[0], g->rel[0], s0);
  src(x, g->s[1], g->rel[1], s1);
  x->p0_used = 1;
  mask_text(mask ? mask : 15, m);
  put(&x->body, "p0%s = %s(%s, %s)%s;\n", m, cmp_func(x, g->ctrl), s0, s1, m);
}

/* Translates mova: the rounded value into a0. */
static void op_mova(gx *x, const gins *g) {
  char s0[128], m[8];
  int mask = TOK_MASK(g->dst);
  if (x->pixel || reg_type(g->dst) != RT_ADDR || g->ns < 1) {
    x->fail = 1;
    return;
  }
  src(x, g->s[0], g->rel[0], s0);
  x->a0_used = 1;
  mask_text(mask ? mask : 15, m);
  put(&x->body, "a0%s = ivec4(floor(%s + 0.5))%s;\n", m, s0, m);
}

/* Translates texkill: discards the pixel when a component of the
 * register (its write mask) is less than 0. */
static void op_texkill(gx *x, const gins *g) {
  char r[64], m[8];
  int mask = TOK_MASK(g->dst), c, k = 0;
  if (reg_type(g->dst) == RT_TEXTURE && x->major < 3 && reg_num(g->dst) < 8)
    sprintf(r, "gl_TexCoord[%d]", reg_num(g->dst));
  else if (reg_type(g->dst) == RT_INPUT && x->major >= 3)
    src_reg(x, g->dst & ~0x00FF0000UL, 0, r);
  else
    dst_reg(x, g->dst, r);
  mask_text(mask ? mask : 15, m);
  put(&x->body, "if (");
  for (c = 0; c < 4; c++)
    if ((mask ? mask : 15) & (1 << c))
      put(&x->body, "%s%s.%c < 0.0", k++ ? " || " : "", r, comp(c));
  put(&x->body, ") discard;\n");
}

/* Translates the instruction inst with its parameters p (n tokens). */
static void translate_ins(gx *x, DWORD inst, const DWORD *p, UINT n) {
  gins g;
  int op = (int)(inst & 0xFFFF);
  if (op == SH_DCL) {
    if (n < 2)
      x->fail = 1;
    else
      op_dcl(x, p);
    return;
  }
  if (op == SH_DEF || op == SH_DEFI || op == SH_DEFB) {
    if (n < (op == SH_DEFB ? 2u : 5u))
      x->fail = 1;
    else
      op_def(x, op, p);
    return;
  }
  if (!read_ins(inst, p, n, &g)) {
    x->fail = 1;
    return;
  }
  if (!x->in_func && op != SH_LABEL && op != SH_NOP) {
    /* Instructions after the ret of d3d_main and before a label. */
    x->fail = 1;
    return;
  }
  switch (op) {
  case SH_NOP:
    break;
  case SH_TEX:
  case SH_TEXLDL:
  case SH_TEXLDD:
    op_tex(x, &g);
    break;
  case SH_TEXKILL:
    op_texkill(x, &g);
    break;
  case SH_SETP:
    op_setp(x, &g);
    break;
  case SH_MOVA:
    op_mova(x, &g);
    break;
  case SH_M4x4:
  case SH_M4x3:
  case SH_M3x4:
  case SH_M3x3:
  case SH_M3x2:
    op_matrix(x, &g);
    break;
  default:
    if (!has_dst(op))
      op_flow(x, &g);
    else
      op_arith(x, &g);
    break;
  }
}

/* ---- The shader ---- */

/* Gives 1 when the version token v is a shader of shader model 2 or 3
 * of the type of pixel. */
static int version_ok(DWORD v, int pixel, int *major, int *minor) {
  *major = (int)((v >> 8) & 0xFF);
  *minor = (int)(v & 0xFF);
  if ((v >> 16) != (pixel ? 0xFFFFu : 0xFFFEu))
    return 0;
  return (*major == 2 && (*minor == 0 || *minor == 1)) || (*major == 3 && *minor == 0);
}

/* Checks the tokens of a shader of shader model 2 or 3: the version and
 * the lengths of the instructions. Gives the number of tokens with the
 * end token, or 0. */
UINT sh_glsl_check(const DWORD *tok, int pixel) {
  int major, minor;
  UINT i = 1;
  if (!version_ok(tok[0], pixel, &major, &minor))
    return 0;
  for (;;) {
    DWORD inst = tok[i++];
    int op = (int)(inst & 0xFFFF);
    if (op == SH_END)
      return i;
    if (i > 0x10000)
      return 0;
    if (op == SH_COMMENT)
      i += (inst >> 16) & 0x7FFF;
    else
      i += TOK_LEN(inst);
  }
}

/* Writes the declarations of the shader of x to out. */
static void declarations(gx *x, sbuf *out) {
  const char *p = x->pixel ? "p" : "v";
  int n;
  put(out, "#version 110\n");
  if (x->nconsts || x->rel_consts)
    put(out, "uniform vec4 %sc[%d];\n", p, x->rel_consts ? (x->pixel ? 224 : 256) : x->nconsts);
  if (x->ints)
    put(out, "uniform ivec4 %si[16];\n", p);
  if (x->bools)
    put(out, "uniform bool %sb[16];\n", p);
  if (x->pos_used)
    put(out, "uniform float d3d_rth;\n");
  for (n = 0; n < MAX_TEMPS; n++)
    if (x->temps & (1u << n))
      put(out, "vec4 r%d;\n", n);
  if (x->a0_used)
    put(out, "ivec4 a0;\n");
  if (x->al_used)
    put(out, "int aL;\n");
  if (x->p0_used)
    put(out, "bvec4 p0;\n");
  put(out, "vec4 d3d_t;\n");
  put(out, "vec4 d3d_cmp(vec4 a, vec4 b, vec4 c) {\n"
           "  return vec4(a.x >= 0.0 ? b.x : c.x, a.y >= 0.0 ? b.y : c.y,\n"
           "              a.z >= 0.0 ? b.z : c.z, a.w >= 0.0 ? b.w : c.w);\n}\n");
  if (x->pixel) {
    for (n = 0; n < 16; n++) {
      static const char *const types[5] = {"", "", "sampler2D", "samplerCube", "sampler3D"};
      if (x->samp_type[n])
        put(out, "uniform %s s%d;\n", types[x->samp_type[n]], n);
    }
    if (x->major >= 3)
      for (n = 0; n < 16; n++) {
        int u = (x->in_use[n] - 1) >> 4, i = (x->in_use[n] - 1) & 15;
        if (x->in_use[n] && is_varying(u, i)) {
          char name[32];
          semantic(x, u, i, name);
          put(out, "varying vec4 %s;\n", name);
        }
      }
    if (x->pos_used)
      put(out, "vec4 vPos;\n");
    if (x->face_used)
      put(out, "vec4 vFace;\n");
    put(out, "vec4 oC0, oC1, oC2, oC3;\nvec4 oDepth;\n");
  } else {
    put(out, "vec4 d3d_lit(vec4 s) {\n"
             "  float p = clamp(s.w, -127.9961, 127.9961);\n"
             "  return vec4(1.0, max(s.x, 0.0), s.x > 0.0 && s.y > 0.0 ? pow(s.y, p) : 0.0, 1.0);\n"
             "}\n");
    for (n = 0; n < 16; n++)
      if (x->slot[n] >= 0)
        put(out, "attribute vec4 v%d;\n", n);
    if (x->major >= 3) {
      for (n = 0; n < MAX_OUT; n++) {
        int u = (x->out_use[n] - 1) >> 4, i = (x->out_use[n] - 1) & 15;
        if (!x->out_use[n])
          continue;
        put(out, "vec4 o%d;\n", n);
        if (u != U_POSITION && u != U_PSIZE && is_varying(u, i)) {
          char name[32];
          semantic(x, u, i, name);
          put(out, "varying vec4 %s;\n", name);
        }
      }
    } else {
      put(out, "vec4 oPos, oFog, oPts, oD0, oD1;\n");
      for (n = 0; n < 8; n++)
        if (x->oT & (1u << n))
          put(out, "vec4 oT%d;\n", n);
    }
  }
  for (n = 0; n < MAX_LABELS; n++)
    if (x->labels[n >> 3] & (1 << (n & 7)))
      put(out, "void l%d();\n", n);
}

/* Writes the main function of a vertex shader: the start values, the
 * call of d3d_main and the outputs. */
static void vs_main(gx *x, sbuf *out) {
  const char *fogw = (x->key & D3DC_SH_FOGW) ? "pos.w" : "1.0";
  int n;
  put(out, "void main() {\nvec4 pos = vec4(0.0, 0.0, 0.0, 1.0);\n");
  if (x->major < 3) {
    put(out, "oPos = pos;\noFog = vec4(1.0);\noPts = vec4(1.0);\noD0 = vec4(1.0);\n"
             "oD1 = vec4(0.0);\n");
    for (n = 0; n < 8; n++)
      if (x->oT & (1u << n))
        put(out, "oT%d = vec4(0.0, 0.0, 0.0, 1.0);\n", n);
  } else {
    for (n = 0; n < MAX_OUT; n++)
      if (x->out_use[n])
        put(out, "o%d = vec4(0.0, 0.0, 0.0, 1.0);\n", n);
  }
  put(out, "d3d_main();\n");
  if (x->major < 3) {
    put(out, "pos = oPos;\ngl_FrontColor = oD0;\ngl_FrontSecondaryColor = oD1;\n");
    for (n = 0; n < 8; n++)
      if (x->oT & (1u << n))
        put(out, "gl_TexCoord[%d] = oT%d;\n", n, n);
    if (x->oPts) {
      put(out, "gl_PointSize = oPts.x;\n");
      x->flags |= D3DC_SH_PSIZE;
    }
    put(out, "gl_FogFragCoord = %s;\n", x->oFog && !(x->key & D3DC_SH_FOGW) ? "oFog.x" : fogw);
  } else {
    int fog = 0;
    for (n = 0; n < MAX_OUT; n++) {
      int u = (x->out_use[n] - 1) >> 4, i = (x->out_use[n] - 1) & 15;
      char name[32];
      if (!x->out_use[n] || !(x->out_written & (1u << n)))
        continue;
      if (u == U_POSITION && i == 0) {
        put(out, "pos = o%d;\n", n);
      } else if (u == U_PSIZE && i == 0) {
        put(out, "gl_PointSize = o%d.x;\n", n);
        x->flags |= D3DC_SH_PSIZE;
      } else if (semantic(x, u, i, name)) {
        put(out, "gl_FogFragCoord = o%d.x;\n", n);
        fog = 1;
      } else {
        put(out, "%s = o%d;\n", name, n);
      }
    }
    if (!fog)
      put(out, "gl_FogFragCoord = %s;\n", fogw);
  }
  /* Direct3D: z is 0 to w in clip space. GL: z is -w to w. */
  put(out, "gl_Position = vec4(pos.xy, pos.z * 2.0 - pos.w, pos.w);\n}\n");
}

/* Writes the main function of a pixel shader: the start values, the
 * call of d3d_main, the fog of ps_2_0 and ps_2_x and the outputs. */
static void ps_main(gx *x, sbuf *out) {
  int f = (int)((x->key >> D3DC_SH_FOG_SHIFT) & 3);
  put(out, "void main() {\n");
  if (x->pos_used)
    put(out, "vPos = vec4(gl_FragCoord.x - 0.5, d3d_rth - gl_FragCoord.y - 0.5, gl_FragCoord.zw);\n");
  /* The front faces of Direct3D (clockwise) are the back faces of GL in
   * softgfx. */
  if (x->face_used)
    put(out, "vFace = vec4(gl_FrontFacing ? -1.0 : 1.0);\n");
  put(out, "oC0 = vec4(0.0);\noC1 = oC0;\noC2 = oC0;\noC3 = oC0;\noDepth = vec4(gl_FragCoord.z);\nd3d_main();\n");
  if (f && x->major < 3) {
    static const char *const fog[4] = {
        NULL, "(gl_Fog.end - z) * gl_Fog.scale", "exp(-gl_Fog.density * z)",
        "exp(-(gl_Fog.density * z) * (gl_Fog.density * z))"};
    put(out, "float z = gl_FogFragCoord;\nfloat f = clamp(%s, 0.0, 1.0);\n", fog[f]);
    put(out, "oC0.rgb = mix(gl_Fog.color.rgb, oC0.rgb, f);\n");
  }
  if (x->colors > 1) {
    /* Multiple render targets: oC# goes to the color buffer #. */
    int n;
    for (n = 0; n < x->colors; n++)
      put(out, "gl_FragData[%d] = oC%d;\n", n, n);
  } else {
    put(out, "gl_FragColor = oC0;\n");
  }
  if (x->depth_written) {
    put(out, "gl_FragDepth = clamp(oDepth.x, 0.0, 1.0);\n");
    x->flags |= D3DC_SH_DEPTH;
  }
  put(out, "}\n");
}

/* Writes the GLSL shader of the tokens tok with the key to a new text,
 * and fills info. Gives NULL when the shader is not correct or there
 * is no memory. */
char *sh_glsl_text(const DWORD *tok, int pixel, const signed char *slot, uint32_t key,
                   sh_glsl_info *info) {
  gx *x;
  sbuf out;
  UINT i = 1, ntok = sh_glsl_check(tok, pixel);
  int n;
  char *text = NULL;
  if (!ntok)
    return NULL;
  x = (gx *)calloc(1, sizeof(*x));
  if (!x)
    return NULL;
  memset(&out, 0, sizeof(out));
  x->pixel = pixel;
  x->key = key;
  x->slot = slot;
  version_ok(tok[0], pixel, &x->major, &x->minor);
  put(&x->head, "");
  start_func(x, -1);
  while (!x->fail) {
    DWORD inst = tok[i++];
    int op = (int)(inst & 0xFFFF);
    if (op == SH_END)
      break;
    if (op == SH_COMMENT) {
      i += (inst >> 16) & 0x7FFF;
      continue;
    }
    translate_ins(x, inst, tok + i, TOK_LEN(inst));
    i += TOK_LEN(inst);
  }
  if (x->depth)
    x->fail = 1;
  if (x->in_func)
    put(&x->body, "}\n");
  for (n = 0; n < MAX_LABELS / 8; n++)
    if (x->called[n] & ~x->labels[n])
      x->fail = 1;
  /* A vertex shader of shader model 3 must declare its position. */
  if (!x->fail) {
    declarations(x, &out);
    put(&out, "%s%s", x->head.p ? x->head.p : "", x->body.p ? x->body.p : "");
    if (pixel)
      ps_main(x, &out);
    else
      vs_main(x, &out);
  }
  if (!x->fail && !x->head.err && !x->body.err && !out.err) {
    text = out.p;
    out.p = NULL;
    if (info) {
      info->nconsts = x->rel_consts ? (pixel ? 224 : 256) : x->nconsts;
      info->ints = x->ints;
      info->bools = x->bools;
      info->samplers = 0;
      for (n = 0; n < 16; n++)
        if (x->samp_type[n])
          info->samplers |= 1u << n;
      info->flags = x->flags;
      info->pos = x->pos_used;
    }
  }
  free(out.p);
  free(x->head.p);
  free(x->body.p);
  free(x);
  return text;
}
