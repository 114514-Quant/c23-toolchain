// FEATURES: lang.decl.vla
// pointer arithmetic and ptrdiff on VLA rows (runtime element size)
#include <stdio.h>
int main(void) {
  int r = 2, c = 4;
  int m[r][c];
  for (int i = 0; i < r; i++)
    for (int j = 0; j < c; j++)
      m[i][j] = 10 * i + j;
  printf("%ld\n", (long)(m[1] - m[0]));
  printf("%d %d\n", m[0][3], m[1][1]);
  printf("%zu\n", sizeof m[0]);
  printf("%d\n", *(*(m + 1) + 2));
  return 0;
}
