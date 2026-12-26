// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 5;
  int v[n];
  printf("%zu\n", sizeof v);
  n = 9;
  int w[n];
  printf("%zu\n", sizeof w);
  int m = 3;
  printf("%zu\n", sizeof(int[m]));
  return 0;
}
