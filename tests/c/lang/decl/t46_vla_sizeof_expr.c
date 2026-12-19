// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 2;
  printf("%zu %zu\n", sizeof(int[n]), sizeof(int[n][n]));
  return 0;
}
