#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.expr.pointer-arith lang.expr.subscript
// ORACLE: any
int main(void) {
  int a[5] = {10, 20, 30, 40, 50};
  int *p = a;
  int s = 0;
  for (int i = 0; i < 5; i++) s += *(p + i);
  int d = *(a + 3) - *p;
  printf("%d %d\n", s, d);
  return 0;
}
