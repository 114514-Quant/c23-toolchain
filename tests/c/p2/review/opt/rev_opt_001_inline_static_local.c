// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.decl.static-local lang.func.definition
// Review: PH2-OPT-INLINE. A static local inside an inlined callee must stay a single
// object shared by every inlined site (no per-site duplication), and the caller's own
// static local must not collide with the callee's.
#include <stdio.h>
static int counter(void) {
  static int n = 0;
  n++;
  return n;
}
static int caller_local(void) {
  static int m = 100;
  m += 10;
  return m;
}
int main(void) {
  int a = counter();
  int b = counter();
  int c = counter();
  int x = caller_local();
  int y = caller_local();
  int d = counter();
  printf("%d %d %d\n", a, b, c);
  printf("%d %d\n", x, y);
  printf("%d\n", d);
  return 0;
}
