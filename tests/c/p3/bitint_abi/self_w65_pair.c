// self_w65_pair: two consecutive wide _BitInt(65) arguments and a 16-byte struct of
// two _BitInt(65) members - register-pair placement and the struct-in-registers path
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.struct-arg
#include <stdio.h>
typedef _BitInt(65) b65;
struct two65 { b65 lo; b65 hi; };   /* 32 bytes -> MEMORY */
static b65 sub65(b65 a, b65 b) { return a - b; }
static struct two65 mk2(b65 a, b65 b) { struct two65 s; s.lo = a; s.hi = b; return s; }
static b65 take2(struct two65 s) { return s.hi - s.lo; }
int main(void) {
  b65 r = sub65((_BitInt(65))1 << 62, -((_BitInt(65))1 << 62));
  struct two65 s = mk2((_BitInt(65))1000000000000000000wb, -((_BitInt(65))1 << 63));
  printf("%d %d %d\n", (int)(r == (b65)1 << 63), (int)(take2(s) == -9223372036854775808wb - 1000000000000000000wb), (int)(sizeof(struct two65) == 32));
  return 0;
}
