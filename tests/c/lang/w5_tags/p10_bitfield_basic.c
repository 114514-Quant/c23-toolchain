// FEATURES: lang.decl.bitfield lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct Flags { unsigned a : 1; unsigned b : 3; unsigned c : 12; };

int main(void) {
  _Static_assert(sizeof(struct Flags) == 4, "size");
  struct Flags f = { 0 };
  f.a = 1;
  f.b = 5;
  f.c = 4095;
  printf("%u %u %u\n", f.a, f.b, f.c);
  f.b = 8;   /* unsigned 3-bit field wraps modulo 8 */
  printf("%u\n", f.b);
  return 0;
}
