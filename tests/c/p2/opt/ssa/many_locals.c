#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith
// ORACLE: any
int main(void) {
  int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6;
  int g = a + b, h = c + d, i = e + f;
  int j = g * h - i;
  printf("%d\n", j);
  return 0;
}
