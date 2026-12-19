// FEATURES: lang.init.array lang.init.brace-elision
// ORACLE: any
#include <stdio.h>
int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
int n[2][3] = {1, 2, 3, 4, 5, 6};
int p[2][3] = {{1}, {4, 5}};
int main(void) {
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d%d:%d ", i, j, m[i][j]);
  printf("\n");
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d%d:%d ", i, j, n[i][j]);
  printf("\n");
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) printf("%d%d:%d ", i, j, p[i][j]);
  printf("\n");
  return 0;
}
