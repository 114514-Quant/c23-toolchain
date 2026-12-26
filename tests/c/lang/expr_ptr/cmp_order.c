// FEATURES: lang.expr.pointer-compare lang.expr.relational
// MODE: run
#include <stdio.h>
int main(void) {
  int a[5] = {9, 7, 5, 3, 1};
  int *p = a + 1, *q = a + 3;
  printf("%d %d %d\n", p < q, p > q, p == q);
  printf("%d %d\n", p <= q, q >= p);
  int *r = a;
  printf("%d %d\n", r < q, r < p);
  printf("%d %d\n", q - 1 == p, q != p);
  return 0;
}
