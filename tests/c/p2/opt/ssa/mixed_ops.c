#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith lang.expr.div-mod lang.type.uac
// ORACLE: any
int main(void) {
  int a = 17, b = 5;
  unsigned u = 20u;
  int q = a / b, r = a % b;
  unsigned v = u >> 2;
  printf("%d %d %u\n", q, r, v);
  return 0;
}
