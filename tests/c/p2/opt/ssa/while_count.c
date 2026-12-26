#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.while lang.expr.arith
// ORACLE: any
int main(void) {
  int n = 12345, c = 0;
  while (n) { n /= 10; c++; }
  printf("%d\n", c);
  return 0;
}
