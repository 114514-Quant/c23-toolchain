#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith
// ORACLE: any
int main(void) {
  int x = 4;
  int *p = &x;
  *p = *p + 1;
  int y = x;
  printf("%d %d\n", x, y);
  return 0;
}
