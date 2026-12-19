// FEATURES: lang.expr.subscript lang.decl.array-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int t[2][3][4];
  int i, j, k, n = 0;
  for (int x = 0; x < 2; x++)
    for (int y = 0; y < 3; y++)
      for (int z = 0; z < 4; z++)
        t[x][y][z] = n++;
  printf("%d %d %d\n", t[0][0][0], t[1][2][3], t[0][2][1]);
  printf("%d\n", t[1][0][0] - t[0][0][0]);
  return 0;
}
