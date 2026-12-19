// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// ORACLE: any
// C11 6.5.3.4p2: sizeof evaluates its operand only when the operand type is
// variably modified. a[i++] on a 3-D VLA has VLA row type int[m][k] so i
// increments; b[j++] on a fixed array has type int so j is untouched
// (GCC/clang print "48 1 4 0").
#include <stdio.h>
int main(void) {
  int n = 2, m = 3, k = 4, i = 0, j = 0;
  int a[n][m][k];
  int b[4];
  size_t s = sizeof(a[i++]);
  size_t t = sizeof(b[j++]);
  printf("%zu %d %zu %d\n", s, i, t, j);
  return 0;
}
