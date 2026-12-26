// FEATURES: lang.expr.pointer-compare lang.expr.relational
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5] = {1, 2, 3, 4, 5};
  int *p = &a[0], *q = &a[3];
  printf("%d\n", p < q);
  printf("%d\n", q <= p);
  printf("%d\n", q > p);
  printf("%d\n", p >= q);
  printf("%d\n", p < p + 1);
  printf("%d\n", &a[4] > &a[0]);
  /* one past the last element compares greater than the last element */
  int *e = a + 5;
  printf("%d\n", e > &a[4]);
  printf("%d\n", e >= a);
  char *s = "hello";
  char *t = s + 4;
  printf("%d\n", s < t);
  return 0;
}
