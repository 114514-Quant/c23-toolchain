// FEATURES: lang.expr.sizeof-vla lang.expr.subscript lang.decl.vla
// MODE: run
#include <stdio.h>
int main(void) {
  int r = 3, c = 4;
  int m[r][c];
  for (int i = 0; i < r; i++)
    for (int j = 0; j < c; j++)
      m[i][j] = 10 * i + j;
  printf("%d %d\n", m[0][0], m[2][3]);
  printf("%zu %zu\n", sizeof m, sizeof m[0]);
  return 0;
}
