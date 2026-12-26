// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
static int n_from(int k) { return k * 2; }
int main(void) {
  int n = n_from(3);
  int v[n];
  printf("%zu\n", sizeof v / sizeof v[0]);
  return 0;
}
