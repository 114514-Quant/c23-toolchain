// p2/opt/loop/invariant_scalar: loop-invariant scalar computations (a product,
// an invariant condition, an invariant subexpression of the induction term) may
// be hoisted; the accumulated results must be identical either way.
// FEATURES: lang.opt.o2 lang.opt.loop lang.stmt.for lang.stmt.if lang.expr.arith
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long hoist_prod(int n, int k, int c) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += (long)k * c + i; /* k*c does not change in the loop */
  return s;
}

static long hoist_cond(int n, int k) {
  long s = 0;
  for (int i = 0; i < n; i++) {
    if (k > 0) /* invariant condition */
      s += i;
    else
      s -= i;
  }
  return s;
}

static long hoist_part(int n, int a, int b) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += (long)a * a * b + i * i; /* a*a*b invariant, i*i varies */
  return s;
}

int main(void) {
  long r1 = hoist_prod(5, 3, 7);
  long r2 = hoist_prod(0, 3, 7);
  long r3 = hoist_cond(6, 2);
  long r4 = hoist_cond(6, -1);
  long r5 = hoist_part(4, 3, 5);
  printf("%ld %ld %ld %ld %ld\n", r1, r2, r3, r4, r5);
  return 0;
}
