// FEATURES: lang.opt.ssa lang.expr.arith lang.expr.compound-assign
// ORACLE: any
#include <stdio.h>
/* dead value computations must go, volatile and printf side effects must stay. */
int main(void) {
  volatile int v = 4;
  int dead = v * 3961 + (v / 7) - (v % 3) * 11;   /* never used */
  int live = 0;
  live += v * 2;
  live += v > 3 ? -1 : 2;
  printf("%d %d\n", live, v);
  return 0;
}
