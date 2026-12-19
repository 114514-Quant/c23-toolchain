// FEATURES: lang.init.compound-literal
// ORACLE: any
#include <stdio.h>
struct S { int x; int y; };
int main(void) {
  struct S s = (struct S){1, 2};
  struct S *p = &(struct S){3, 4};
  p->x = 30;
  printf("%d %d %d %d\n", s.x, s.y, p->x, p->y);
  return 0;
}
