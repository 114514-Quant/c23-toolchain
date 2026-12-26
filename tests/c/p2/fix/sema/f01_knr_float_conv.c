// FEATURES: lang.std.knr-def lang.type.promotion
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// C11 6.9.1p10 (K&R float parameter): the caller passes the default-promoted
// double, and the callee must convert it back to float, so the body sees a
// float object. A double argument that is not exactly representable as float
// therefore loses precision across the call (GCC/clang print "1 1 0 1").
#include <stdio.h>
int f(x) float x; { return x == 0.1f; }   /* f(0.1): double truncated to float */
int g(x) float x; { return x == 0.1; }    /* g(0.1): float precision lost vs 0.1 */
int h(x) float x; { double d = x; return d == 0.1f; }
int main(void) {
  printf("%d %d %d %d\n", f(0.1f), f(0.1), g(0.1), h(0.1));
  return 0;
}
