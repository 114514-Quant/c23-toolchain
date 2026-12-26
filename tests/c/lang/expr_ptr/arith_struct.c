// FEATURES: lang.expr.pointer-arith lang.expr.addr-deref
// MODE: run
#include <stdio.h>
struct P { int x; int y; };
int main(void) {
  struct P a[3] = {{1, 2}, {3, 4}, {5, 6}};
  struct P *p = a;
  printf("%d %d\n", p->x, p->y);
  p++;
  printf("%d %d\n", p->x, (*p).y);
  p += 1;
  printf("%d\n", p->x - a->x);
  printf("%td\n", (char *)p - (char *)a);
  return 0;
}
