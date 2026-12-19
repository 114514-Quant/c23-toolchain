// FEATURES: lang.expr.const-expr lang.expr.shift lang.expr.bitwise
// Shift and bitwise operators in constant expressions
#include <stdio.h>
int a[1 << 6];
int b[0xFF & 0x0F];
int c[0xF0 | 0x0F];
int d[0xFF ^ 0x0F];
int e[~0 + 2];
int f[100 >> 2];
int main(void) {
  _Static_assert((1 << 10) == 1024, "shl");
  _Static_assert((1u << 31) == 2147483648u, "shl31");
  _Static_assert((0xFF & 0x0F) == 0x0F, "and");
  _Static_assert((0xF0 | 0x0F) == 0xFF, "or");
  _Static_assert((0xFF ^ 0x0F) == 0xF0, "xor");
  _Static_assert(~0 == -1, "not");
  _Static_assert((100 >> 2) == 25, "shr");
  _Static_assert((5 & 3) == 1, "and2");
  printf("%u %u %u %u %u %u\n",
         (unsigned)(sizeof a / sizeof *a), (unsigned)(sizeof b / sizeof *b),
         (unsigned)(sizeof c / sizeof *c), (unsigned)(sizeof d / sizeof *d),
         (unsigned)(sizeof e / sizeof *e), (unsigned)(sizeof f / sizeof *f));
  return 0;
}
