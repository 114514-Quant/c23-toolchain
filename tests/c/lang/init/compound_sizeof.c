// FEATURES: lang.init.compound-literal lang.expr.sizeof

#include <stdio.h>
struct S { int x, y; };
int main(void) {
  printf("%d %d\n", (int)sizeof((int[]){1, 2, 3}), (int)sizeof((struct S){0}));
  int *p = (int[10]){[8] = 8};
  printf("%d %d %d\n", p[8], p[9], (int)sizeof((int[10]){0}));
  return 0;
}
