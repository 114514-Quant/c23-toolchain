// FEATURES: lang.decl.vla lang.expr.subscript
// MODE: run
// ORACLE: any
// A fully-variable 3-D VLA is subscriptable row by row: a[i][j][k] stores and
// loads, sizeof(a[0][0]) is the inner row int[k] and sizeof(a[0]) is int[m][k]
// (C11 6.5.2.1, 6.5.3.4p2; GCC/clang print "7 1 16 48").
#include <stdio.h>
int main(void) {
  int n = 2, m = 3, k = 4;
  int a[n][m][k];
  a[1][2][3] = 7;
  a[0][0][0] = 1;
  printf("%d %d %zu %zu\n", a[1][2][3], a[0][0][0], sizeof(a[0][0]), sizeof(a[0]));
  return 0;
}
