// FEATURES: lang.decl.bitfield lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct Z { unsigned a : 3; unsigned : 0; unsigned b : 20; };

int main(void) {
  /* a zero-width bit-field ends the unit: b starts a new one */
  _Static_assert(sizeof(struct Z) == 8, "size");
  struct Z z = { 0 };
  z.a = 7;
  z.b = 1000000;
  printf("%u %u %d\n", z.a, z.b, (int)sizeof(struct Z));
  return 0;
}
