/* math.c - the vectors, matrices, quaternions and colors of retained
 * mode.
 *
 * The matrices use row vectors: a point p goes to p * M, and the
 * translation is in row 3.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* Sets M to the identity matrix. */
void rm_identity(D3DRMMATRIX4D m) {
  int i, j;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      m[i][j] = i == j ? 1.0f : 0.0f;
}

/* Sets R to the product A * B (row vectors: A applies first). R can be A or B. */
void rm_mul(D3DRMMATRIX4D r, D3DRMMATRIX4D a, D3DRMMATRIX4D b) {
  D3DRMMATRIX4D t;
  int i, j;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      t[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + a[i][3] * b[3][j];
  memcpy(r, t, sizeof(t));
}

/* Sets R to the inverse of the affine matrix M. R can be M. */
void rm_inverse(D3DRMMATRIX4D r, D3DRMMATRIX4D m) {
  /* The inverse of the 3x3 part, then the translation. */
  D3DRMMATRIX4D t;
  D3DVALUE det, id;
  int i;
  t[0][0] = m[1][1] * m[2][2] - m[1][2] * m[2][1];
  t[0][1] = m[0][2] * m[2][1] - m[0][1] * m[2][2];
  t[0][2] = m[0][1] * m[1][2] - m[0][2] * m[1][1];
  t[1][0] = m[1][2] * m[2][0] - m[1][0] * m[2][2];
  t[1][1] = m[0][0] * m[2][2] - m[0][2] * m[2][0];
  t[1][2] = m[0][2] * m[1][0] - m[0][0] * m[1][2];
  t[2][0] = m[1][0] * m[2][1] - m[1][1] * m[2][0];
  t[2][1] = m[0][1] * m[2][0] - m[0][0] * m[2][1];
  t[2][2] = m[0][0] * m[1][1] - m[0][1] * m[1][0];
  det = m[0][0] * t[0][0] + m[0][1] * t[1][0] + m[0][2] * t[2][0];
  if (det == 0.0f) {
    rm_identity(r);
    return;
  }
  id = 1.0f / det;
  for (i = 0; i < 3; i++) {
    t[i][0] *= id;
    t[i][1] *= id;
    t[i][2] *= id;
    t[i][3] = 0.0f;
  }
  for (i = 0; i < 3; i++)
    t[3][i] = -(m[3][0] * t[0][i] + m[3][1] * t[1][i] + m[3][2] * t[2][i]);
  t[3][3] = 1.0f;
  memcpy(r, t, sizeof(t));
}

/* Gives the point V transformed by M. */
D3DVECTOR rm_xform(D3DRMMATRIX4D m, const D3DVECTOR *v) {
  D3DVECTOR r;
  r.x = v->x * m[0][0] + v->y * m[1][0] + v->z * m[2][0] + m[3][0];
  r.y = v->x * m[0][1] + v->y * m[1][1] + v->z * m[2][1] + m[3][1];
  r.z = v->x * m[0][2] + v->y * m[1][2] + v->z * m[2][2] + m[3][2];
  return r;
}

/* Gives the direction V transformed by M, with no translation. */
D3DVECTOR rm_xdir(D3DRMMATRIX4D m, const D3DVECTOR *v) {
  D3DVECTOR r;
  r.x = v->x * m[0][0] + v->y * m[1][0] + v->z * m[2][0];
  r.y = v->x * m[0][1] + v->y * m[1][1] + v->z * m[2][1];
  r.z = v->x * m[0][2] + v->y * m[1][2] + v->z * m[2][2];
  return r;
}

/* Gives a vector from three values. */
D3DVECTOR rm_vec(D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  D3DVECTOR v;
  v.x = x;
  v.y = y;
  v.z = z;
  return v;
}

/* Gives the dot product of A and B. */
D3DVALUE rm_dot(const D3DVECTOR *a, const D3DVECTOR *b) {
  return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* Gives the cross product A x B. */
D3DVECTOR rm_cross(const D3DVECTOR *a, const D3DVECTOR *b) {
  return rm_vec(a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z,
                a->x * b->y - a->y * b->x);
}

/* Gives V with length 1. A zero vector stays zero. */
D3DVECTOR rm_norm(D3DVECTOR v) {
  D3DVALUE l = (D3DVALUE)sqrt(rm_dot(&v, &v));
  if (l > 0.0f) {
    v.x /= l;
    v.y /= l;
    v.z /= l;
  }
  return v;
}

/* Changes a value from 0 to 1 into a byte from 0 to 255, with clamping. */
unsigned rm_byte(D3DVALUE v) {
  if (!(v > 0.0f))
    return 0;
  if (v >= 1.0f)
    return 255;
  return (unsigned)(v * 255.0f + 0.5f);
}

/* Sets M to a rotation of THETA radians about the axis (X, Y, Z). */
void rm_rotation(D3DRMMATRIX4D m, D3DVALUE x, D3DVALUE y, D3DVALUE z, D3DVALUE theta) {
  /* A rotation that turns a point theta radians about the axis, in the
   * direction of the left-handed system (clockwise when the axis points
   * to the viewer). */
  D3DVECTOR a = rm_norm(rm_vec(x, y, z));
  D3DVALUE c = (D3DVALUE)cos(theta), s = (D3DVALUE)sin(theta), t = 1.0f - c;
  rm_identity(m);
  m[0][0] = t * a.x * a.x + c;
  m[0][1] = t * a.x * a.y + s * a.z;
  m[0][2] = t * a.x * a.z - s * a.y;
  m[1][0] = t * a.x * a.y - s * a.z;
  m[1][1] = t * a.y * a.y + c;
  m[1][2] = t * a.y * a.z + s * a.x;
  m[2][0] = t * a.x * a.z + s * a.y;
  m[2][1] = t * a.y * a.z - s * a.x;
  m[2][2] = t * a.z * a.z + c;
}

/* ---- The public functions ---- */

D3DCOLOR D3DRMAPI D3DRMCreateColorRGB(D3DVALUE red, D3DVALUE green, D3DVALUE blue) {
  return D3DRMCreateColorRGBA(red, green, blue, 1.0f);
}

/* Makes a D3DCOLOR from red, green, blue and alpha values from 0 to 1. */
D3DCOLOR D3DRMAPI D3DRMCreateColorRGBA(D3DVALUE red, D3DVALUE green, D3DVALUE blue,
                                       D3DVALUE alpha) {
  return ((D3DCOLOR)rm_byte(alpha) << 24) | ((D3DCOLOR)rm_byte(red) << 16) |
         ((D3DCOLOR)rm_byte(green) << 8) | (D3DCOLOR)rm_byte(blue);
}

/* Gives the alpha part of C, from 0 to 1. */
D3DVALUE D3DRMAPI D3DRMColorGetAlpha(D3DCOLOR c) {
  return (D3DVALUE)((c >> 24) & 0xFF) / 255.0f;
}

/* Gives the red part of C, from 0 to 1. */
D3DVALUE D3DRMAPI D3DRMColorGetRed(D3DCOLOR c) {
  return (D3DVALUE)((c >> 16) & 0xFF) / 255.0f;
}

/* Gives the green part of C, from 0 to 1. */
D3DVALUE D3DRMAPI D3DRMColorGetGreen(D3DCOLOR c) {
  return (D3DVALUE)((c >> 8) & 0xFF) / 255.0f;
}

/* Gives the blue part of C, from 0 to 1. */
D3DVALUE D3DRMAPI D3DRMColorGetBlue(D3DCOLOR c) {
  return (D3DVALUE)(c & 0xFF) / 255.0f;
}

/* Sets D to S1 + S2 and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorAdd(LPD3DVECTOR d, LPD3DVECTOR s1, LPD3DVECTOR s2) {
  *d = rm_vec(s1->x + s2->x, s1->y + s2->y, s1->z + s2->z);
  return d;
}

/* Sets D to S1 - S2 and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorSubtract(LPD3DVECTOR d, LPD3DVECTOR s1, LPD3DVECTOR s2) {
  *d = rm_vec(s1->x - s2->x, s1->y - s2->y, s1->z - s2->z);
  return d;
}

/* Sets D to the reflection of RAY about the normal NORM and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorReflect(LPD3DVECTOR d, LPD3DVECTOR ray, LPD3DVECTOR norm) {
  /* The reflection of ray about the normal: 2 (n.r) n - r. */
  D3DVALUE k = 2.0f * rm_dot(ray, norm);
  *d = rm_vec(k * norm->x - ray->x, k * norm->y - ray->y, k * norm->z - ray->z);
  return d;
}

/* Sets D to S1 x S2 and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorCrossProduct(LPD3DVECTOR d, LPD3DVECTOR s1, LPD3DVECTOR s2) {
  *d = rm_cross(s1, s2);
  return d;
}

/* Gives the dot product of S1 and S2. */
D3DVALUE D3DRMAPI D3DRMVectorDotProduct(LPD3DVECTOR s1, LPD3DVECTOR s2) {
  return rm_dot(s1, s2);
}

/* Gives V length 1 and gives V. A zero vector becomes (1, 0, 0). */
LPD3DVECTOR D3DRMAPI D3DRMVectorNormalize(LPD3DVECTOR v) {
  D3DVALUE l = D3DRMVectorModulus(v);
  if (l == 0.0f) {
    *v = rm_vec(1.0f, 0.0f, 0.0f);
    return v;
  }
  *v = rm_vec(v->x / l, v->y / l, v->z / l);
  return v;
}

/* Gives the length of V. */
D3DVALUE D3DRMAPI D3DRMVectorModulus(LPD3DVECTOR v) {
  return (D3DVALUE)sqrt(rm_dot(v, v));
}

/* Sets R to V rotated by THETA radians about AXIS and gives R. */
LPD3DVECTOR D3DRMAPI D3DRMVectorRotate(LPD3DVECTOR r, LPD3DVECTOR v, LPD3DVECTOR axis,
                                       D3DVALUE theta) {
  D3DRMMATRIX4D m;
  D3DVECTOR t = *v;
  rm_rotation(m, axis->x, axis->y, axis->z, theta);
  *r = rm_xdir(m, &t);
  return r;
}

/* Sets D to S * FACTOR and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorScale(LPD3DVECTOR d, LPD3DVECTOR s, D3DVALUE factor) {
  *d = rm_vec(s->x * factor, s->y * factor, s->z * factor);
  return d;
}

/* Sets D to a random vector with length 1 and gives D. */
LPD3DVECTOR D3DRMAPI D3DRMVectorRandom(LPD3DVECTOR d) {
  *d = rm_vec((D3DVALUE)rand() / (D3DVALUE)RAND_MAX - 0.5f,
              (D3DVALUE)rand() / (D3DVALUE)RAND_MAX - 0.5f,
              (D3DVALUE)rand() / (D3DVALUE)RAND_MAX - 0.5f);
  return D3DRMVectorNormalize(d);
}

/* Sets QUAT to a rotation of THETA radians about V and gives QUAT. */
LPD3DRMQUATERNION D3DRMAPI D3DRMQuaternionFromRotation(LPD3DRMQUATERNION quat, LPD3DVECTOR v,
                                                       D3DVALUE theta) {
  D3DVECTOR a = rm_norm(*v);
  D3DVALUE s = (D3DVALUE)sin(theta * 0.5f);
  quat->s = (D3DVALUE)cos(theta * 0.5f);
  quat->v = rm_vec(a.x * s, a.y * s, a.z * s);
  return quat;
}

/* Sets Q to the product A * B and gives Q. */
LPD3DRMQUATERNION D3DRMAPI D3DRMQuaternionMultiply(LPD3DRMQUATERNION q, LPD3DRMQUATERNION a,
                                                   LPD3DRMQUATERNION b) {
  D3DRMQUATERNION r;
  D3DVECTOR c = rm_cross(&a->v, &b->v);
  r.s = a->s * b->s - rm_dot(&a->v, &b->v);
  r.v = rm_vec(a->s * b->v.x + b->s * a->v.x + c.x, a->s * b->v.y + b->s * a->v.y + c.y,
               a->s * b->v.z + b->s * a->v.z + c.z);
  *q = r;
  return q;
}

/* Sets Q to the spherical interpolation from A to B at ALPHA and gives Q. */
LPD3DRMQUATERNION D3DRMAPI D3DRMQuaternionSlerp(LPD3DRMQUATERNION q, LPD3DRMQUATERNION a,
                                                LPD3DRMQUATERNION b, D3DVALUE alpha) {
  D3DVALUE d = a->s * b->s + rm_dot(&a->v, &b->v), ka, kb, sgn = 1.0f;
  D3DRMQUATERNION r;
  if (d < 0.0f) {
    d = -d;
    sgn = -1.0f;
  }
  if (d < 0.9999f) {
    D3DVALUE th = (D3DVALUE)acos(d), s = (D3DVALUE)sin(th);
    ka = (D3DVALUE)sin((1.0f - alpha) * th) / s;
    kb = (D3DVALUE)sin(alpha * th) / s;
  } else {
    ka = 1.0f - alpha;
    kb = alpha;
  }
  kb *= sgn;
  r.s = ka * a->s + kb * b->s;
  r.v = rm_vec(ka * a->v.x + kb * b->v.x, ka * a->v.y + kb * b->v.y, ka * a->v.z + kb * b->v.z);
  *q = r;
  return q;
}

/* Sets M to the rotation matrix of the quaternion Q. */
void D3DRMAPI D3DRMMatrixFromQuaternion(D3DRMMATRIX4D m, LPD3DRMQUATERNION q) {
  D3DVALUE w = q->s, x = q->v.x, y = q->v.y, z = q->v.z;
  rm_identity(m);
  m[0][0] = 1.0f - 2.0f * (y * y + z * z);
  m[0][1] = 2.0f * (x * y + w * z);
  m[0][2] = 2.0f * (x * z - w * y);
  m[1][0] = 2.0f * (x * y - w * z);
  m[1][1] = 1.0f - 2.0f * (x * x + z * z);
  m[1][2] = 2.0f * (y * z + w * x);
  m[2][0] = 2.0f * (x * z + w * y);
  m[2][1] = 2.0f * (y * z - w * x);
  m[2][2] = 1.0f - 2.0f * (x * x + y * y);
}

/* Sets Q to the quaternion of the rotation part of M and gives Q. */
LPD3DRMQUATERNION D3DRMAPI D3DRMQuaternionFromMatrix(LPD3DRMQUATERNION q, D3DRMMATRIX4D m) {
  /* The inverse of D3DRMMatrixFromQuaternion. */
  D3DVALUE tr = m[0][0] + m[1][1] + m[2][2], s;
  if (tr > 0.0f) {
    s = (D3DVALUE)sqrt(tr + 1.0f) * 2.0f;
    q->s = 0.25f * s;
    q->v = rm_vec((m[1][2] - m[2][1]) / s, (m[2][0] - m[0][2]) / s, (m[0][1] - m[1][0]) / s);
  } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
    s = (D3DVALUE)sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
    q->s = (m[1][2] - m[2][1]) / s;
    q->v = rm_vec(0.25f * s, (m[0][1] + m[1][0]) / s, (m[2][0] + m[0][2]) / s);
  } else if (m[1][1] > m[2][2]) {
    s = (D3DVALUE)sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
    q->s = (m[2][0] - m[0][2]) / s;
    q->v = rm_vec((m[0][1] + m[1][0]) / s, 0.25f * s, (m[1][2] + m[2][1]) / s);
  } else {
    s = (D3DVALUE)sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
    q->s = (m[0][1] - m[1][0]) / s;
    q->v = rm_vec((m[2][0] + m[0][2]) / s, (m[1][2] + m[2][1]) / s, 0.25f * s);
  }
  return q;
}
