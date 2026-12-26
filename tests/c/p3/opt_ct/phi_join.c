// FEATURES: lang.opt.ssa lang.expr.relational lang.expr.conditional
// ORACLE: any
#include <stdio.h>
/* value joins across branches: constant propagation through merges. */
int main(void) {
  int a = 0, b = 0;
  for (int i = 0; i < 5; i++) {
    int x;
    if (i % 2 == 0) x = i * 2; else x = i * 2 + 1;
    printf("x%d=%d ", i, x);
    a += x;
    b += (x > 4) ? x : -x;
  }
  printf("\n%d %d\n", a, b);
  return 0;
}
