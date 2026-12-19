#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith lang.expr.div-mod
// ORACLE: any
int main(void) {
  int x = 2 + 3 * 4;
  int y = x / 2 - 7;
  printf("%d %d\n", x, y);
  return 0;
}
