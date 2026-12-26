// FEATURES: lang.prog.numeric lang.decl.typedef lang.decl.struct lang.expr.member
// FEATURES: lang.init.array lang.init.designated lang.expr.subscript lang.stmt.for
// FEATURES: lang.stmt.if lang.expr.arith lang.expr.conditional lang.func.many-args
// EXIT: 0
// ORACLE: any
/* Integer matrix arithmetic: 4x4 multiply, identity, transpose, associativity
 * (A*(B*C) == (A*B)*C) and determinant of a 3x3 by cofactor expansion.
 * All values are 64-bit; results are cross-checked in-program. */
#include <stdio.h>

typedef struct {
  long long m[4][4];
  int n;
} Mat;

static unsigned long long rng = 0x243F6A8885A308D3ULL;

static unsigned int next32(void) {
  rng ^= rng << 13;
  rng ^= rng >> 7;
  rng ^= rng << 17;
  return (unsigned int)(rng >> 16);
}

static Mat mat_mul(const Mat *a, const Mat *b) {
  Mat r;
  r.n = a->n;
  for (int i = 0; i < r.n; i++)
    for (int j = 0; j < r.n; j++) {
      long long s = 0;
      for (int k = 0; k < r.n; k++) s += a->m[i][k] * b->m[k][j];
      r.m[i][j] = s;
    }
  return r;
}

static Mat mat_add(const Mat *a, const Mat *b) {
  Mat r;
  r.n = a->n;
  for (int i = 0; i < r.n; i++)
    for (int j = 0; j < r.n; j++) r.m[i][j] = a->m[i][j] + b->m[i][j];
  return r;
}

static Mat mat_transpose(const Mat *a) {
  Mat r;
  r.n = a->n;
  for (int i = 0; i < r.n; i++)
    for (int j = 0; j < r.n; j++) r.m[i][j] = a->m[j][i];
  return r;
}

static int mat_eq(const Mat *a, const Mat *b) {
  for (int i = 0; i < a->n; i++)
    for (int j = 0; j < a->n; j++)
      if (a->m[i][j] != b->m[i][j]) return 0;
  return 1;
}

static long long det3(const long long m[3][3]) {
  return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
         m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
         m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

int main(void) {
  Mat a, b, c;
  a.n = b.n = c.n = 4;
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) {
      a.m[i][j] = (int)(next32() % 19) - 9;
      b.m[i][j] = (int)(next32() % 19) - 9;
      c.m[i][j] = (int)(next32() % 19) - 9;
    }
  Mat ab = mat_mul(&a, &b), bc = mat_mul(&b, &c);
  Mat ab_c = mat_mul(&ab, &c), a_bc = mat_mul(&a, &bc);
  int assoc = mat_eq(&ab_c, &a_bc);

  Mat ident;
  ident.n = 4;
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) ident.m[i][j] = i == j ? 1 : 0;
  Mat ai = mat_mul(&a, &ident), ia = mat_mul(&ident, &a);
  int ident_ok = mat_eq(&ai, &a) && mat_eq(&ia, &a);

  Mat at = mat_transpose(&a), att = mat_transpose(&at);
  int trans_ok = mat_eq(&att, &a);
  Mat bt = mat_transpose(&b), at2 = mat_transpose(&a);
  Mat abt = mat_transpose(&ab), bt_at = mat_mul(&bt, &at2);
  int trans_mul_ok = mat_eq(&abt, &bt_at);

  long long d3[3][3] = {{2, -3, 1}, {2, 0, -1}, {1, 4, 5}};
  long long det = det3(d3); /* = 2*(0*5 - (-1)*4) - (-3)*(2*5 - (-1)*1) + 1*(2*4 - 0*1) = 8+33+8 = 49 */

  long long trace = 0, frob = 0;
  for (int i = 0; i < 4; i++) {
    trace += ab.m[i][i];
    for (int j = 0; j < 4; j++) frob += ab.m[i][j] * ab.m[i][j];
  }
  printf("assoc=%d ident=%d trans=%d transmul=%d\n", assoc, ident_ok, trans_ok, trans_mul_ok);
  printf("det3=%lld trace_ab=%lld frob_ab=%lld\n", det, trace, frob);
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 4; j++) printf("%6lld", ab.m[i][j]);
    putchar('\n');
  }
  return (assoc && ident_ok && trans_ok && trans_mul_ok && det == 49) ? 0 : 1;
}
