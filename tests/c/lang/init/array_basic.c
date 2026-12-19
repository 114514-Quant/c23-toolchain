// FEATURES: lang.init.array lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5] = {1, 2, 3};
  int b[] = {9, 8, 7, 6};
  int c[3] = {7, 8, 9};
  int d[4] = {0};
  for (int i = 0; i < 5; i++) printf("%d ", a[i]);
  printf("\n");
  for (int i = 0; i < 4; i++) printf("%d ", b[i]);
  printf("\n");
  for (int i = 0; i < 3; i++) printf("%d ", c[i]);
  printf("\n");
  for (int i = 0; i < 4; i++) printf("%d ", d[i]);
  printf("\n");
  printf("%zu %zu\n", sizeof b / sizeof b[0], sizeof a);
  return 0;
}
