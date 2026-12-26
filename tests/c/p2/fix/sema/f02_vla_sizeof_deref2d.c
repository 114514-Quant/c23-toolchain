// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// ORACLE: any
// C11 6.5.3.4p2: sizeof(*a) where `a` is a 2-D VLA has the completed row type
// int[m], evaluated at runtime (GCC/clang print "20 20 4").
#include <stdio.h>
int main(void) {
  int n = 2, m = 5;
  int a[n][m];
  printf("%zu %zu %zu\n", sizeof(*a), sizeof(a[0]), sizeof(a[0][0]));
  return 0;
}
