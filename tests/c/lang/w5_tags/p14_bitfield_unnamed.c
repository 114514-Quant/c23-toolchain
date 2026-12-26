// FEATURES: lang.decl.bitfield lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct P { unsigned a : 4; unsigned : 4; unsigned b : 8; };

int main(void) {
  /* an unnamed 4-bit field is padding inside the same unit */
  _Static_assert(sizeof(struct P) == 4, "size");
  struct P p = { 0 };
  p.a = 15;
  p.b = 255;
  printf("%u %u\n", p.a, p.b);
  return 0;
}
