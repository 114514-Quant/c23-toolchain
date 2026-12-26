// CFLAGS: -O2
// ORACLE: any
// MODE: run
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.stmt.for lang.expr.arith
// Review: PH2 inline size/growth budgets. Whether a call is inlined or kept is
// an implementation decision; the observable result must be identical either way.
// Deep chains, a large callee called repeatedly, and nested same-callee calls.
#include <stdio.h>
static int a1(int x) { return x + 1; }
static int a2(int x) { return x * 2; }
static int a3(int x) { return x - 3; }
static int a4(int x) { return x ^ 7; }
static int a5(int x) { return x | 1; }
static int a6(int x) { return x & 255; }
static int a7(int x) { return x % 100; }
static int a8(int x) { return x / 3; }
static int big(int x) {
  int p = x * 3, q = x + 11, r = x - 5, s = x ^ 13, t = x | 2, u = x & 62, v = x % 9, w = x / 4;
  int y = p + q * r - s, z = t * u + v - w;
  return y * 2 + z - x + p + q + r + s + t + u + v + w;
}
int main(void) {
  int v = 100;
  v = a1(v); v = a2(v); v = a3(v); v = a4(v); v = a5(v); v = a6(v); v = a7(v); v = a8(v);
  printf("%d\n", v);
  int acc = 0;
  for (int i = 0; i < 12; i++) acc += big(i);
  printf("%d\n", acc);
  printf("%d\n", big(big(4)));
  printf("%d\n", a1(a1(a1(a1(a1(0))))));
  return 0;
}
