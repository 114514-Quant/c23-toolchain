// FEATURES: lang.decl.bitfield lang.expr.sizeof lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>

struct B1 { unsigned a : 1; unsigned b : 2; };
struct B2 { unsigned a : 3; unsigned b : 5; unsigned c : 8; };

int main(void) {
  _Static_assert(sizeof(struct B1) == 4, "b1");
  _Static_assert(sizeof(struct B2) == 4, "b2");
  struct B1 x;
  x.a = 1;
  x.b = 3;
  printf("%u %u %d\n", x.a, x.b, (int)sizeof(struct B1));
  struct B2 y;
  y.a = 7;
  y.b = 31;
  y.c = 200;
  printf("%u %u %u %d\n", y.a, y.b, y.c, (int)sizeof(struct B2));
  return 0;
}
