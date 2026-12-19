// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int r = 2, c = 3;
  int m[r][c];
  for (int i = 0; i < r; i++)
    for (int j = 0; j < c; j++)
      m[i][j] = 10 * i + j;
  int s = 0;
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++)
      s += m[i][j];
  printf("%d %d\n", m[1][2], s);
  return 0;
}
