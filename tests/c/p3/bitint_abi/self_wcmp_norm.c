// self_wcmp_norm: comparisons and zero tests of wide _BitInt values whose padding
// bits (above bit N-1) may be dirty - values round-trip through memory and across
// calls, so the compare/eq0 helpers must see canonical padding
// ORACLE: clang
// FEATURES: lang.type.bitint
#include <stdio.h>
typedef _BitInt(65) b65;
typedef unsigned _BitInt(65) u65;
typedef _BitInt(96) b96;
typedef unsigned _BitInt(96) u96;
static int isNeg(b65 x) { return x < 0; }
static int isZero(b65 x) { return x == 0; }
static int nz(b65 x) { return !x; }
int main(void) {
  b65 vals[4] = { -1wb, 0wb, -((b65)1 << 63), (b65)-((u65)1 << 64) };
  int ok = 1;
  for (int i = 0; i < 4; i++) {
    b65 v = vals[i];
    b65 w = v;                 /* memory round-trip */
    ok &= isNeg(w) == (v < 0);
    ok &= isZero(w) == (v == 0);
    ok &= nz(w) == !v;
    ok &= (w == v) && !(w != v) && (w <= v) && (w >= v);
  }
  b96 m = (b96)-((u96)1 << 95);   /* the minimum, -2^95 */
  ok &= m < 0 && m == (b96)-((u96)1 << 95);
  u65 u = (u65)1 << 64;
  u |= 3;
  ok &= (u > 0) && (u == ((u65)1 << 64) + 3);
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
