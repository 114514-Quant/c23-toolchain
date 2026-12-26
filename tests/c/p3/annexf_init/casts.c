// FEATURES: lang.type.float-conv lang.type.float-arith
// ORACLE: any
// MODE: run
// C23 6.7.9p13 + Annex F.8.2: casts in static initializers round correctly
// (overflow to inf, underflow to 0, round-to-nearest on precision loss).
#include <stdio.h>
#include <string.h>
static void P(const char *t, double v) {
  unsigned long long b; memcpy(&b, &v, 8); printf("%s %016llx\n", t, b);
}
static float f1 = (float)16777217;
static float f2 = (float)-16777217;
static double d1 = (double)9007199254740993;
static double d2 = (double)(float)0.1;
static float f3 = (float)1.1e75;
static float f4 = (float)1e-50;
static double d3 = 1e309;
static float f5 = (float)1e300;
int main(void) {
  P("f1", f1);
  P("f2", f2);
  P("f3", f3);
  P("f4", f4);
  P("d1", d1);
  P("d2", d2);
  P("d3", d3);
  P("f5", f5);
  return 0;
}
