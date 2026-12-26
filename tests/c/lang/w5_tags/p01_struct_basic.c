// FEATURES: lang.decl.struct lang.expr.member lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Point { int x; int y; };

int main(void) {
  _Static_assert(sizeof(struct Point) == 8, "size");
  struct Point p = { 3, 4 };
  struct Point *q = &p;
  q->x = 10;
  p.y = 20;
  printf("%d %d %d\n", p.x, p.y, (int)sizeof(struct Point));
  printf("%d %d\n", (int)offsetof(struct Point, x), (int)offsetof(struct Point, y));
  return 0;
}
