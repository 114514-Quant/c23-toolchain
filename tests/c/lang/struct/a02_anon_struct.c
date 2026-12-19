// FEATURES: lang.decl.anon-member lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct P { int id; struct { short x; short y; }; };

int main(void) {
  _Static_assert(sizeof(struct P) == 8, "p");
  _Static_assert(offsetof(struct P, x) == 4, "x");
  _Static_assert(offsetof(struct P, y) == 6, "y");
  struct P p;
  p.id = 7;
  p.x = 100;
  p.y = -3;
  printf("%d %d %d\n", p.id, p.x, p.y);
  return 0;
}
