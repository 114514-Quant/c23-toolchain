// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// sizeof of a block-scope 2-D VLA and of its rows (C11 6.5.3.4p2: sizeof(a) is the
// whole object, sizeof(a[0]) one row), plus indexing through the row step.
#include <stdio.h>
int main(void) {
  int n = 2, m = 3;
  int a[n][m];
  a[0][1] = 5;
  a[1][2] = 7;
  printf("%d %d %d %d %d\n", (int)sizeof(a), (int)sizeof(a[0]), (int)sizeof(a[0][0]), a[0][1], a[1][2]);
  return 0;
}
