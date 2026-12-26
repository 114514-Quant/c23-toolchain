// FEATURES: lang.init.compound-literal
#include <stdio.h>
struct S { int x, y; };
struct Wrap { struct S s; int tag; };
int main(void) {
  int *q = (int[5]){[4] = 9};
  struct Wrap *w = &(struct Wrap){{1, 2}, 3};
  struct S *s2 = &(struct S){.y = 20, .x = 10};
  printf("%d %d %d\n", q[0], q[4], q[1]);
  printf("%d %d\n", w->s.x, w->tag);
  printf("%d %d\n", s2->x, s2->y);
  return 0;
}
