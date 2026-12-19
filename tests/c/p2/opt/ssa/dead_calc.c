#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith
// ORACLE: any
int main(void) {
  int dead = 111 * 222;
  int live = 7;
  (void)dead;
  printf("%d\n", live);
  return 0;
}
