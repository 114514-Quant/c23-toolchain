// FEATURES: lang.expr.sizeof-vla
// MODE: run
#include <stdio.h>
int main(void) {
  int n = 2;
  int v[n * 2];
  printf("%zu\n", sizeof v);
  int k = 0;
  int w[k += 3];
  printf("%d %zu\n", k, sizeof w);
  return 0;
}
