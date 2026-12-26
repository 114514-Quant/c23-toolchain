// MODE: run
// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// Several VLAs declared from different size expressions: each `sizeof` must pick up
// its own object's recorded size.
#include <stdio.h>
static long sq(int x) { return (long)x * x; }
int main(void) {
  int a = 3, b = 4;
  int p[(int)sq(a)];
  int q[a + b];
  int r[b * 2];
  printf("%zu %zu %zu\n", sizeof p, sizeof q, sizeof r);
  return 0;
}
