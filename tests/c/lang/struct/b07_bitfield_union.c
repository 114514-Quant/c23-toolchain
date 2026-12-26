// FEATURES: lang.decl.bitfield lang.decl.union lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
/* bit-fields inside a union viewed through the whole word */
union UB { unsigned u; struct { unsigned lo : 16; unsigned hi : 16; } h; };
union UW { unsigned u; struct { unsigned a : 4; unsigned b : 28; } w; };

int main(void) {
  _Static_assert(sizeof(union UB) == 4, "ub");
  _Static_assert(sizeof(union UW) == 4, "uw");
  union UB x;
  x.u = 0x12345678u;
  printf("%u %u\n", x.h.lo, x.h.hi);
  x.h.lo = 0xFFFFu;
  printf("%u\n", x.u);
  union UW w;
  w.u = 0;
  w.w.a = 0xF;
  w.w.b = 1;
  printf("%u\n", w.u);
  return 0;
}
