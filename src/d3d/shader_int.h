/* shader_int.h - the parts that the shader translators share.
 *
 * shader.c changes the shaders of shader model 1 into ARB programs.
 * glsl.c changes the shaders of shader model 2 and 3 into GLSL. Both
 * read the same tokens.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3D_SHADER_INT_H
#define SGFX_D3D_SHADER_INT_H

#include "core_int.h"

/* The opcodes of the shader tokens (D3DSIO_). Direct3D 8 and 9 use the
 * same values. */
enum {
  SH_NOP = 0, SH_MOV, SH_ADD, SH_SUB, SH_MAD, SH_MUL, SH_RCP, SH_RSQ, SH_DP3, SH_DP4, SH_MIN,
  SH_MAX, SH_SLT, SH_SGE, SH_EXP, SH_LOG, SH_LIT, SH_DST, SH_LRP, SH_FRC, SH_M4x4, SH_M4x3,
  SH_M3x4, SH_M3x3, SH_M3x2,
  SH_CALL, SH_CALLNZ, SH_LOOP, SH_RET, SH_ENDLOOP, SH_LABEL, SH_DCL, SH_POW, SH_CRS, SH_SGN,
  SH_ABS, SH_NRM, SH_SINCOS, SH_REP, SH_ENDREP, SH_IF, SH_IFC, SH_ELSE, SH_ENDIF, SH_BREAK,
  SH_BREAKC, SH_MOVA, SH_DEFB, SH_DEFI,
  SH_TEXCOORD = 64, SH_TEXKILL, SH_TEX, SH_TEXBEM, SH_TEXBEML, SH_TEXREG2AR, SH_TEXREG2GB,
  SH_TEXM3x2PAD, SH_TEXM3x2TEX, SH_TEXM3x3PAD, SH_TEXM3x3TEX, SH_TEXM3x3DIFF, SH_TEXM3x3SPEC,
  SH_TEXM3x3VSPEC, SH_EXPP, SH_LOGP, SH_CND, SH_DEF, SH_TEXREG2RGB, SH_TEXDP3TEX,
  SH_TEXM3x2DEPTH, SH_TEXDP3, SH_TEXM3x3, SH_TEXDEPTH, SH_CMP, SH_BEM,
  SH_DP2ADD, SH_DSX, SH_DSY, SH_TEXLDD, SH_SETP, SH_TEXLDL, SH_BREAKP,
  SH_PHASE = 0xFFFD, SH_COMMENT = 0xFFFE, SH_END = 0xFFFF
};

/* The register types (D3DSPR_). */
enum {
  RT_TEMP = 0, RT_INPUT, RT_CONST, RT_ADDR, RT_RASTOUT, RT_ATTROUT, RT_TEXCRDOUT, RT_CONSTINT,
  RT_COLOROUT, RT_DEPTHOUT, RT_SAMPLER, RT_CONSTBOOL = 14, RT_LOOP, RT_MISC = 17, RT_LABEL,
  RT_PREDICATE
};
#define RT_TEXTURE RT_ADDR

/* A text that grows. err is 1 after a failed allocation. */
typedef struct sbuf {
  char *p;
  size_t len, cap;
  int err;
} sbuf;

/* Adds the printf text fmt to b. */
void sh_put(sbuf *b, const char *fmt, ...);
#define put sh_put

/* Gives the register type of a parameter token. Direct3D 9 keeps two
 * more bits of the type in bits 11 and 12. */
static inline int reg_type(DWORD t) {
  return (int)(((t >> 28) & 7) | ((t >> 8) & 0x18));
}

/* Gives the register number of a parameter token. */
static inline int reg_num(DWORD t) {
  return (int)(t & 0x7FF);
}

/* ---- Shader model 2 and 3 (glsl.c) ---- */

/* What a GLSL shader uses, for the draws. */
typedef struct sh_glsl_info {
  int nconsts;     /* the float constants of the uniform array */
  int ints, bools; /* 1 when the shader reads the integer or boolean constants */
  DWORD samplers;  /* the samplers of a pixel shader (bit n: sampler n) */
  DWORD flags;     /* D3DC_SH_ */
  int pos;         /* 1 when a pixel shader reads vPos (uniform d3d_rth) */
} sh_glsl_info;

/* Checks the tokens of a shader of shader model 2 or 3. Gives the
 * number of tokens with the end token, or 0. */
UINT sh_glsl_check(const DWORD *tok, int pixel);
/* Writes the GLSL shader of the tokens tok with the key to a new text,
 * and fills info. slot gives the attribute of each input register of a
 * vertex shader. Gives NULL when the shader is not correct. */
char *sh_glsl_text(const DWORD *tok, int pixel, const signed char *slot, uint32_t key,
                   sh_glsl_info *info);

#endif
