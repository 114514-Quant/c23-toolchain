// FEATURES: lang.init.designated lang.init.array
#include <stdio.h>
int main(void) {
  int a[2][3] = {[1][2] = 6, [0][1] = 2};
  int b[2][3] = {[1] = {4, 5, 6}, [0][0] = 1};
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d", a[i][j]);
  printf("\n");
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d ", b[i][j]);
  printf("\n");
  return 0;
}
