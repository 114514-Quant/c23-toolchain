// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// ORACLE: any
// C11 6.5.3.4p2: the sizeof operand is evaluated (side effects included) when its
// type is variably modified. a[i++] has type int[m], a VLA, so i must become 1
// (GCC/clang print "12 1").
#include <stdio.h>
int main(void) {
  int n = 2, m = 3, i = 0;
  int a[n][m];
  size_t s = sizeof(a[i++]);
  printf("%zu %d\n", s, i);
  return 0;
}
