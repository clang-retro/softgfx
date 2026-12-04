/* math.c - the 3 x 2 matrices of softgfx Direct2D.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d2d_int.h"

#define D2D_PI 3.14159265358979323846f

/* Sets m to the identity matrix. */
void d2d_mat_identity(D2D1_MATRIX_3X2_F *m) {
  m->_11 = 1.0f;
  m->_12 = 0.0f;
  m->_21 = 0.0f;
  m->_22 = 1.0f;
  m->_31 = 0.0f;
  m->_32 = 0.0f;
}

/* Sets out to a then b. */
void d2d_mat_mul(D2D1_MATRIX_3X2_F *out, const D2D1_MATRIX_3X2_F *a, const D2D1_MATRIX_3X2_F *b) {
  D2D1_MATRIX_3X2_F r;
  r._11 = a->_11 * b->_11 + a->_12 * b->_21;
  r._12 = a->_11 * b->_12 + a->_12 * b->_22;
  r._21 = a->_21 * b->_11 + a->_22 * b->_21;
  r._22 = a->_21 * b->_12 + a->_22 * b->_22;
  r._31 = a->_31 * b->_11 + a->_32 * b->_21 + b->_31;
  r._32 = a->_31 * b->_12 + a->_32 * b->_22 + b->_32;
  *out = r;
}

/* Sets out to the inverse of m. Gives 0 when m has no inverse. */
int d2d_mat_invert(D2D1_MATRIX_3X2_F *out, const D2D1_MATRIX_3X2_F *m) {
  D2D1_MATRIX_3X2_F r;
  double det = (double)m->_11 * m->_22 - (double)m->_12 * m->_21;
  if (det == 0.0 || !isfinite(det))
    return 0;
  r._11 = (float)(m->_22 / det);
  r._12 = (float)(-m->_12 / det);
  r._21 = (float)(-m->_21 / det);
  r._22 = (float)(m->_11 / det);
  r._31 = (float)((m->_21 * (double)m->_32 - m->_22 * (double)m->_31) / det);
  r._32 = (float)((m->_12 * (double)m->_31 - m->_11 * (double)m->_32) / det);
  *out = r;
  return 1;
}

/* Gives the point p changed by m. */
d2d_pt d2d_mat_apply(const D2D1_MATRIX_3X2_F *m, d2d_pt p) {
  d2d_pt r;
  if (!m)
    return p;
  r.x = p.x * m->_11 + p.y * m->_21 + m->_31;
  r.y = p.x * m->_12 + p.y * m->_22 + m->_32;
  return r;
}

/* Gives the larger singular value of the linear part of m. */
float d2d_mat_scale(const D2D1_MATRIX_3X2_F *m) {
  double a, b, c, d, s1, s2;
  if (!m)
    return 1.0f;
  a = m->_11;
  b = m->_12;
  c = m->_21;
  d = m->_22;
  s1 = a * a + b * b + c * c + d * d;
  s2 = sqrt((a * a + b * b - c * c - d * d) * (a * a + b * b - c * c - d * d) +
            4.0 * (a * c + b * d) * (a * c + b * d));
  return (float)sqrt((s1 + s2) / 2.0);
}

/* Gives 1 when m only scales and moves. */
int d2d_mat_axis_aligned(const D2D1_MATRIX_3X2_F *m) {
  return !m || (m->_12 == 0.0f && m->_21 == 0.0f);
}

/* Makes a matrix that turns by angle degrees (clockwise in a space
 * where y goes down) around center. */
void WINAPI SgfxD2D1MakeRotateMatrix(FLOAT angle, D2D1_POINT_2F center, D2D1_MATRIX_3X2_F *matrix) {
  float r = angle * (D2D_PI / 180.0f);
  float s = sinf(r), c = cosf(r);
  matrix->_11 = c;
  matrix->_12 = s;
  matrix->_21 = -s;
  matrix->_22 = c;
  matrix->_31 = center.x - center.x * c + center.y * s;
  matrix->_32 = center.y - center.x * s - center.y * c;
}

/* Makes a matrix that skews by angleX and angleY degrees around
 * center. */
void WINAPI SgfxD2D1MakeSkewMatrix(FLOAT angleX, FLOAT angleY, D2D1_POINT_2F center,
                                   D2D1_MATRIX_3X2_F *matrix) {
  float tx = tanf(angleX * (D2D_PI / 180.0f));
  float ty = tanf(angleY * (D2D_PI / 180.0f));
  matrix->_11 = 1.0f;
  matrix->_12 = ty;
  matrix->_21 = tx;
  matrix->_22 = 1.0f;
  matrix->_31 = -center.y * tx;
  matrix->_32 = -center.x * ty;
}

/* Gives TRUE when the matrix has an inverse. */
BOOL WINAPI SgfxD2D1IsMatrixInvertible(const D2D1_MATRIX_3X2_F *matrix) {
  D2D1_MATRIX_3X2_F r;
  return d2d_mat_invert(&r, matrix) ? TRUE : FALSE;
}

/* Changes the matrix to its inverse. Gives FALSE (and does not change
 * the matrix) when it has no inverse. */
BOOL WINAPI SgfxD2D1InvertMatrix(D2D1_MATRIX_3X2_F *matrix) {
  return d2d_mat_invert(matrix, matrix) ? TRUE : FALSE;
}

#ifndef SGFX_WINDOWS
/* On the systems without d2d1.dll, the functions also have the names of
 * d2d1.dll. */

/* Makes a rotation matrix (as SgfxD2D1MakeRotateMatrix). */
void WINAPI D2D1MakeRotateMatrix(FLOAT angle, D2D1_POINT_2F center, D2D1_MATRIX_3X2_F *matrix) {
  SgfxD2D1MakeRotateMatrix(angle, center, matrix);
}

/* Makes a skew matrix (as SgfxD2D1MakeSkewMatrix). */
void WINAPI D2D1MakeSkewMatrix(FLOAT angleX, FLOAT angleY, D2D1_POINT_2F center, D2D1_MATRIX_3X2_F *matrix) {
  SgfxD2D1MakeSkewMatrix(angleX, angleY, center, matrix);
}

/* Gives TRUE when the matrix has an inverse. */
BOOL WINAPI D2D1IsMatrixInvertible(const D2D1_MATRIX_3X2_F *matrix) {
  return SgfxD2D1IsMatrixInvertible(matrix);
}

/* Changes the matrix to its inverse. */
BOOL WINAPI D2D1InvertMatrix(D2D1_MATRIX_3X2_F *matrix) {
  return SgfxD2D1InvertMatrix(matrix);
}
#endif
