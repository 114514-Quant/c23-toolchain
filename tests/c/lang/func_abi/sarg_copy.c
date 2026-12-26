// FEATURES: lang.func.struct-arg lang.expr.assign lang.expr.member
// ORACLE: any
#include <stdio.h>
typedef struct { int x, y; } P;
static void modify(P p) {
  p.x = 99;
  p.y = 99;
}
static P twice(P p) {
  p.x *= 2;
  p.y *= 2;
  return p;
}
int main(void) {
  P a = {1, 2};
  modify(a);
  printf("%d %d\n", a.x, a.y);
  P b = twice(a);
  printf("%d %d %d %d\n", a.x, a.y, b.x, b.y);
  return 0;
}
