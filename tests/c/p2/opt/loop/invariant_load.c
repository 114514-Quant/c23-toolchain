// p2/opt/loop/invariant_load: loads that the loop cannot change (const arrays,
// const struct fields, elements of an array the loop never writes, a pointee
// not written through any pointer in the loop) may be hoisted; results must
// match unoptimized evaluation.
// FEATURES: lang.opt.loop lang.opt.ssa lang.decl.array-declarator lang.decl.struct lang.expr.subscript
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static const long tab[5] = { 3, 1, 4, 1, 5 };
static const struct S { int a, b; } gs = { 10, 20 };

static long load_inv(int n, const long *p) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += p[2] * tab[3] + gs.b; /* every operand is an invariant load */
  return s;
}

static long elem_inv(int n, const long *v, int k) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += v[k] * i; /* v[k] invariant: nothing writes v in the loop */
  return s;
}

int main(void) {
  long v[6] = { 2, 4, 6, 8, 10, 12 };
  long r1 = load_inv(4, v);
  long r2 = load_inv(0, v);
  long r3 = elem_inv(5, v, 1);
  long r4 = elem_inv(3, v, 5);
  printf("%ld %ld %ld %ld\n", r1, r2, r3, r4);
  return 0;
}
