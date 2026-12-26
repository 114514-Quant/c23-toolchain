// FEATURES: lang.init.compound-literal
// ORACLE: any
#include <stdio.h>
struct P { int x, y; };
int sum(struct P *p) { return p->x + p->y; }
int main(void) {
  int *a = (int[]){4, 5, 6};
  struct P p = (struct P){1, 2};
  a[0] += 1;
  printf("%d %d %d\n", a[0], sum(&p), a[2]);
  return 0;
}
