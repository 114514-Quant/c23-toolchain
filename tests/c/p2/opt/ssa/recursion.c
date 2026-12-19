#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.func.recursion lang.expr.arith
// ORACLE: any
static int fact(int n) { return n <= 1 ? 1 : n * fact(n - 1); }
int main(void) {
  printf("%d\n", fact(6));
  return 0;
}
