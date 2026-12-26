// self_w127: _BitInt(127) - two limbs, one padding bit above the sign bit.
// Register-pair passing with ints around it, min/max arithmetic, and limb
// dumps (the top limb is masked to its 63 value bits: padding is unspecified).
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.many-args
#include <stdio.h>
typedef _BitInt(127) b127;
typedef unsigned _BitInt(127) u127;
union v127 { b127 v; unsigned long l[2]; };
static void pl(const char *tag, b127 v) {
  union v127 u;
  u.v = v;
  printf("%s %016lx %016lx\n", tag, u.l[1] & 0x7fffffffffffffffUL, u.l[0]);
}
static b127 muladd(b127 a, b127 b, b127 c) { return a * b + c; }
static b127 pick(int a1, int a2, int a3, int a4, int a5, b127 w, int last) {
  return w + (b127)(a1 + a2 + a3 + a4 + a5 + last);
}
int main(void) {
  b127 max = (b127)(((u127)-1) >> 1);          /* 2^126-1 */
  b127 min = (b127)-((u127)1 << 126);          /* -2^126, the minimum */
  b127 wv = min + ((b127)1 << 100);
  pl("max", max);
  pl("min", min);
  pl("m1", (b127)-1);
  pl("sq", muladd((b127)1 << 62, (b127)1 << 62, 0));      /* 2^124 */
  pl("sqmin", muladd((b127)1 << 62, (b127)1 << 62, min)); /* 2^124-2^126 */
  pl("w", pick(1, 2, 3, 4, 5, wv, 6));
  int ok = max + min == -1;
  ok &= min < 0 && max > 0 && (min >> 126) == -1;
  ok &= muladd((b127)1 << 62, (b127)1 << 62, 0) == (b127)1 << 124;
  ok &= muladd((b127)1 << 62, (b127)1 << 62, min) == ((b127)1 << 124) + min;
  ok &= pick(1, 2, 3, 4, 5, wv, 6) == wv + 21;
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
