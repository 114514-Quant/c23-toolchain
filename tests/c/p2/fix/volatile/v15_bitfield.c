// v15: a volatile bit-field: the read-modify-write of the storage unit keeps
// one volatile read and one volatile write, and the 3-bit field wraps mod 8.
// FEATURES: lang.type.qualifiers lang.decl.struct lang.expr.compound-assign libc.stdio.printf
// MODE: run
#include <stdio.h>
struct B { volatile unsigned f : 3; unsigned g : 5; };
struct B b;
int main(void) {
  b.f = 5;
  b.g = 9;
  unsigned a = b.f;
  unsigned c = b.f;
  b.f = a + c;
  printf("%u %u %u\n", a, c, b.f);
  return 0;
}
