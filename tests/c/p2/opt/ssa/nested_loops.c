#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.for lang.expr.arith
// ORACLE: any
int main(void) {
  int total = 0;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++)
      total += i * j;
  printf("%d\n", total);
  return 0;
}
