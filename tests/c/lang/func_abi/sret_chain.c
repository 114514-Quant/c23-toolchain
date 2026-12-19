// FEATURES: lang.func.struct-ret lang.func.struct-arg lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>
typedef struct { int x, y; } P;
static P mk(int x, int y) { P r = {x, y}; return r; }
static P add(P a, P b) { P r = {a.x + b.x, a.y + b.y}; return r; }
static P neg(P a) { P r = {-a.x, -a.y}; return r; }
int main(void) {
  P r = add(mk(1, 2), mk(3, 4));
  r = add(r, neg(mk(1, 1)));
  printf("%d %d\n", r.x, r.y);
  printf("%d\n", add(mk(10, 20), mk(1, 2)).y);
  return 0;
}
