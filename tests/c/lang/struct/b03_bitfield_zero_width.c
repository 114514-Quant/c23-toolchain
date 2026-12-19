// FEATURES: lang.decl.bitfield lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct Z1 { unsigned a : 4; unsigned : 0; unsigned b : 4; };
struct Z2 { unsigned a : 4; unsigned : 4; unsigned b : 4; };

int main(void) {
  /* zero-width bit-field ends the current unit: b starts a new one */
  _Static_assert(sizeof(struct Z1) == 8, "z1");
  /* unnamed 4-bit field is plain padding inside the same unit */
  _Static_assert(sizeof(struct Z2) == 4, "z2");
  struct Z1 x;
  x.a = 9;
  x.b = 15;
  printf("%u %u %d\n", x.a, x.b, (int)sizeof(struct Z1));
  struct Z2 y;
  y.a = 1;
  y.b = 2;
  printf("%u %u %d\n", y.a, y.b, (int)sizeof(struct Z2));
  return 0;
}
