// FEATURES: lang.init.compound-literal
#include <stdio.h>
struct S { int x, y; };
int main(void) {
  int *p = (int[]){10, 20, 30};
  struct S *sp = &(struct S){7, 8};
  int v = (int){5};
  printf("%d %d %d\n", p[0], p[1], p[2]);
  printf("%d %d\n", sp->x, sp->y);
  printf("%d\n", v);
  p[1] += 5;
  printf("%d\n", p[1]);
  return 0;
}
