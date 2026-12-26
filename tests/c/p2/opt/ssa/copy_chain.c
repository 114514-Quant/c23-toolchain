#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.arith
// ORACLE: any
int main(void) {
  int a = 5;
  int b = a;
  int c = b;
  int d = c + 1;
  printf("%d %d %d %d\n", a, b, c, d);
  return 0;
}
