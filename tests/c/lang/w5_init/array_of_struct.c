// FEATURES: lang.init.struct lang.init.brace-elision
// ORACLE: any
#include <stdio.h>
struct P { int x, y; };
struct P ps[3] = {{1, 2}, {3, 4}, {5, 6}};
int main(void) {
  struct P qs[3] = {{1}, {3, 4}};
  for (int i = 0; i < 3; i++) printf("%d,%d ", ps[i].x, ps[i].y);
  printf("| ");
  for (int i = 0; i < 3; i++) printf("%d,%d ", qs[i].x, qs[i].y);
  printf("\n");
  return 0;
}
