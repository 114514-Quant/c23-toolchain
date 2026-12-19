// FEATURES: lang.expr.sizeof-vla lang.decl.vla
// sizeof of VLA objects, rows and elements (no side effects in the size exprs)
#include <stdio.h>
int main(void) {
  int n = 5;
  int v[n];
  printf("%zu\n", sizeof v);
  int m = 3;
  int w[m][m];
  printf("%zu %zu %zu\n", sizeof w, sizeof w[0], sizeof w[0][0]);
  printf("%zu\n", sizeof v / sizeof v[0]);
  return 0;
}
