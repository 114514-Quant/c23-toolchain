// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// ORACLE: any
// sizeof(*a) where a is a 2-D VLA has the VLA row type int[m]; C11 6.5.3.4p2
// requires sizeof of a variably-modified expression to be accepted and evaluated
// at runtime (GCC/clang print 12).
#include <stdio.h>
int main(void) {
  int n = 2, m = 3;
  int a[n][m];
  printf("%zu\n", sizeof(*a));
  return 0;
}
