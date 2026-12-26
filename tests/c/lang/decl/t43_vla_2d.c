// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int rows = 2, cols = 3;
  int m[rows][cols];
  for (int i = 0; i < rows; i++)
    for (int j = 0; j < cols; j++)
      m[i][j] = 10 * i + j;
  printf("%d %d %zu\n", m[0][2], m[1][1], sizeof m);
  return 0;
}
