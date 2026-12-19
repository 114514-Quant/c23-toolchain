// FEATURES: lang.expr.pointer-arith lang.expr.subscript
// MODE: run
#include <stdio.h>
int main(void) {
  int a[5] = {2, 4, 6, 8, 10};
  int *mid = &a[2];
  printf("%d %d\n", mid[-1], mid[-2]);
  printf("%d\n", mid[2]);
  int *p = a + 4;
  printf("%d\n", p[-4]);
  return 0;
}
