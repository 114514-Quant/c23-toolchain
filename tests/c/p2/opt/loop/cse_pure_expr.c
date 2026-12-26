// p2/opt/loop/cse_pure_expr: duplicated pure subexpressions (same values, no
// intervening stores or calls) may be computed once; the result must equal
// unoptimized evaluation exactly.
// FEATURES: lang.opt.o2 lang.opt.ssa lang.expr.arith lang.expr.div-mod lang.stmt.if
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long dup_expr(int a, int b, int c) {
  int t = a * b + c;
  int x = t * t - (a * b + c) * 2;                 /* a*b+c twice */
  int y = (a + b) * (a - b) + (a + b) / (a - b);   /* a+b and a-b twice */
  unsigned z = ((unsigned)a << 2) | ((unsigned)a << 2); /* a<<2 twice */
  return x + y + (long)z;
}

static int join_dup(int n, int a, int b) {
  int r;
  if (n > 0)
    r = a * b + n;
  else
    r = a * b - n;
  return r + a * b; /* a*b computed on every path */
}

static int switch_dup(int k, int a) {
  int r;
  switch (k) {
    case 0: r = a * 3 + 1; break;
    case 1: r = a * 3 + 2; break;
    default: r = a * 3 + 3; break;
  }
  return r;
}

int main(void) {
  long x1 = dup_expr(7, 3, 5);
  long x2 = dup_expr(-2, 6, 1);
  int j1 = join_dup(4, 7, 3);
  int j2 = join_dup(-4, 7, 3);
  int s1 = switch_dup(0, 5);
  int s2 = switch_dup(1, 5);
  int s3 = switch_dup(9, 5);
  printf("%ld %ld %d %d %d %d %d\n", x1, x2, j1, j2, s1, s2, s3);
  return 0;
}
