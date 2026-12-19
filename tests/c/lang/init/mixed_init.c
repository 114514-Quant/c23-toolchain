// FEATURES: lang.init.designated lang.init.brace-elision
#include <stdio.h>
struct S { int x, y, z; };
int main(void) {
  int a[6] = {1, [3] = 4, 5};
  struct S s = {1, .y = 3, 4};
  int m[2][3] = {[1] = {7, 8, 9}};
  int n[2][3] = {[0] = {1}, [1][2] = 9};
  for (int i = 0; i < 6; i++) printf("%d ", a[i]);
  printf("\n");
  printf("%d %d %d\n", s.x, s.y, s.z);
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d ", m[i][j]);
  printf("\n");
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d ", n[i][j]);
  printf("\n");
  return 0;
}
