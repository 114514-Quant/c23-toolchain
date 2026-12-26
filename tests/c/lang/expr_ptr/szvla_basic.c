// FEATURES: lang.expr.sizeof-vla lang.decl.vla
// MODE: run
#include <stdio.h>
static int f(int n) {
  int v[n];
  return (int)(sizeof v / sizeof v[0]);
}
int main(void) {
  int n = 4;
  int v[n];
  printf("%zu\n", sizeof v);
  for (int i = 0; i < n; i++) v[i] = i * i;
  printf("%d %d\n", v[1], v[3]);
  int m = 7;
  int w[m];
  printf("%zu\n", sizeof w);
  printf("%d %d\n", f(3), f(10));
  return 0;
}
