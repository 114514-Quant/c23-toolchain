// FEATURES: lang.decl.bitfield lang.decl.enum
// ORACLE: any
#include <stdio.h>

enum Color { RED, GREEN, BLUE };
struct C { enum Color c : 2; unsigned n : 6; };

int main(void) {
  _Static_assert(sizeof(struct C) == 4, "size");
  struct C x = { 0 };
  x.c = BLUE;
  x.n = 63;
  printf("%d %u %d\n", (int)x.c, x.n, (int)sizeof(struct C));
  return 0;
}
