// FEATURES: lang.decl.tag-scope lang.decl.struct lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct Pt { int x, y; }; /* file scope */

static int fa(void) {
  struct Pt { long a; }; /* function-scope Pt shadows file Pt */
  struct Pt p = { 99 };
  return (int)p.a + (int)sizeof(struct Pt);
}
static int fb(void) {
  struct Pt p = { 3, 4 };
  return p.x + p.y + (int)sizeof(struct Pt);
}
int main(void) {
  _Static_assert(sizeof(struct Pt) == 8, "file Pt");
  printf("%d %d\n", fa(), fb());
  return 0;
}
