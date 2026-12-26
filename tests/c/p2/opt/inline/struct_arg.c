#include <stdio.h>
// FEATURES: lang.opt.inline lang.decl.struct lang.func.struct-arg lang.func.struct-ret lang.expr.member
// ORACLE: any
typedef struct { int x, y; } pt;
static pt mk(int x, int y) { pt p = { x, y }; return p; }
static int manhattan(pt a, pt b) { int dx = a.x - b.x; int dy = a.y - b.y; return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy); }
int main(void) {
  pt a = mk(1, 2), b = mk(4, 6);
  printf("%d %d %d\n", a.x, a.y, manhattan(a, b));
  return 0;
}
