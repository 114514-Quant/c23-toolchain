#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.if lang.expr.arith
// ORACLE: any
int main(void) {
  int a = 0;
  int b;
  if (a) b = 1; else b = 2;
  printf("%d\n", b + 40);
  return 0;
}
