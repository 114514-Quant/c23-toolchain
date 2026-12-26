// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.expr.logical lang.expr.conditional lang.expr.comma
// Review: PH2-OPT-INLINE / future PH2-OPT-SSA+GVN. A call is evaluated exactly once,
// and short-circuit / ternary / comma positions keep their evaluation counts.
#include <stdio.h>
int g;
static int t(int v) { g += v; return v; }
static int both(int a, int b) { return a * 10 + b; }
int main(void) {
  g = 0; int r1 = t(0) && t(5);
  printf("%d %d\n", g, r1);
  g = 0; int r2 = t(1) && t(5);
  printf("%d %d\n", g, r2);
  g = 0; int r3 = t(2) || t(7);
  printf("%d %d\n", g, r3);
  g = 0; int r4 = t(0) || t(7);
  printf("%d %d\n", g, r4);
  g = 0; int r5 = t(3) ? t(4) : t(100);
  printf("%d %d\n", g, r5);
  g = 0; int r6 = both(t(1), t(2));
  printf("%d %d\n", g, r6);
  g = 0; int r7 = (t(6), t(7));
  printf("%d %d\n", g, r7);
  return 0;
}
