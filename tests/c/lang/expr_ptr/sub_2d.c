// FEATURES: lang.expr.subscript lang.decl.array-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int m[3][4];
  int r, c;
  for (r = 0; r < 3; r++)
    for (c = 0; c < 4; c++)
      m[r][c] = 4 * r + c;
  printf("%d %d %d\n", m[0][0], m[1][2], m[2][3]);
  printf("%d\n", m[1][0] - m[0][0]);
  int *flat = &m[0][0];
  printf("%d %d\n", flat[5], m[1][1]);
  return 0;
}
