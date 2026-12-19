// FEATURES: lang.decl.vla
// MODE: run
// ORACLE: any
// A fully-variable 3-D VLA must be subscriptable like a 2-D one: a[i][j][k] and
// sizeof(a[0][0]) (C11 6.5.2.1, 6.5.3.4p2; GCC/clang print "7 16").
#include <stdio.h>
int main(void) {
  int n = 2, m = 3, k = 4;
  int a[n][m][k];
  a[1][2][3] = 7;
  printf("%d %zu\n", a[1][2][3], sizeof(a[0][0]));
  return 0;
}
