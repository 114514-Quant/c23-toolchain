// FEATURES: lang.init.brace-elision lang.init.array
// ORACLE: any
#include <stdio.h>
int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
int n[2][3] = {1, 2, 3, 4, 5, 6};
int q[2][3] = {{1}, {4, 5}};
int main(void) {
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d:%d ", m[i][j], n[i][j]);
  printf("\n");
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d ", q[i][j]);
  printf("\n");
  return 0;
}
