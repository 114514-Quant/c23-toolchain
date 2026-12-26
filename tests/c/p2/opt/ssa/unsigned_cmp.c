#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.type.uac lang.expr.relational
// ORACLE: any
int main(void) {
  unsigned u = 0u - 1u;
  int r = u > 100u;
  printf("%u %d\n", u, r);
  return 0;
}
