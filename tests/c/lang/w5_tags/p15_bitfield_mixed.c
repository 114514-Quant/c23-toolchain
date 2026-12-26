// FEATURES: lang.decl.bitfield lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct M { unsigned f : 4; unsigned g : 4; char tag; unsigned h : 8; };

int main(void) {
  struct M m = { 0 };
  m.f = 9;
  m.g = 6;
  m.tag = 'k';
  m.h = 200;
  printf("%u %u %c %u\n", m.f, m.g, m.tag, m.h);
  printf("%d\n", (int)sizeof(struct M));
  return 0;
}
