// FEATURES: lang.decl.bitfield lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct C1 { unsigned a : 20; unsigned b : 20; };
struct C2 { unsigned a : 30; unsigned b : 2; };
struct C3 { unsigned a : 30; unsigned b : 3; };

int main(void) {
  /* b does not fit in the remaining bits of the first 4-byte unit: new unit */
  _Static_assert(sizeof(struct C1) == 8, "c1");
  /* 30 + 2 = 32 bits: both fit in one unit */
  _Static_assert(sizeof(struct C2) == 4, "c2");
  /* 30 + 3 > 32: b starts a new unit */
  _Static_assert(sizeof(struct C3) == 8, "c3");
  struct C1 x;
  x.a = 0xFFFFF;
  x.b = 0xFFFFF;
  printf("%u %u %d\n", x.a, x.b, (int)sizeof(struct C1));
  struct C2 y;
  y.a = 0x3FFFFFFF;
  y.b = 3;
  printf("%u %u %d\n", y.a, y.b, (int)sizeof(struct C2));
  return 0;
}
