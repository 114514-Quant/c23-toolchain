// FEATURES: lang.expr.pointer-arith lang.expr.pointer-compare
// MODE: run
#include <stdio.h>
int main(void) {
  int a[3] = {1, 2, 3};
  int *p = a + 3;
  printf("%d\n", p == &a[3]);
  printf("%td\n", p - a);
  printf("%d\n", *(p - 1));
  printf("%d\n", p > a && p >= a + 2);
  return 0;
}
