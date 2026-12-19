// FEATURES: lang.init.designated
#include <stdio.h>
struct S { int x, y, z; };
int main(void) {
  struct S s = {.y = 2, .x = 1, .z = 3};
  struct S t = {.x = 1, .x = 5, .y = 2};
  int a[5] = {[2] = 30, [0] = 10, [4] = 50};
  int b[] = {[3] = 4, [1] = 2};
  int c[6] = {[1] = 1, [1] = 2};
  printf("%d %d %d\n", s.x, s.y, s.z);
  printf("%d %d %d\n", t.x, t.y, t.z);
  for (int i = 0; i < 5; i++) printf("%d ", a[i]);
  printf("\n");
  printf("%zu ", sizeof b / sizeof b[0]);
  for (int i = 0; i < 4; i++) printf("%d ", b[i]);
  printf("\n");
  for (int i = 0; i < 6; i++) printf("%d ", c[i]);
  printf("\n");
  return 0;
}
