#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.for lang.expr.arith
// ORACLE: any
int main(void) {
  int sum = 0;
  for (int i = 1; i <= 10; i++) sum += i;
  printf("%d\n", sum);
  return 0;
}
