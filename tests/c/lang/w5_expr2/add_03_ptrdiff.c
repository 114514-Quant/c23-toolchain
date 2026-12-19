// FEATURES: lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
#include <stddef.h>
int main(void) {
  int a[10];
  int *p = &a[1], *q = &a[8];
  printf("%td\n", q - p);
  printf("%td\n", p - q);
  printf("%d\n", (q - p) == 7);
  char *c1 = (char *)&a[0], *c2 = (char *)&a[3];
  printf("%td\n", c2 - c1);
  printf("%td\n", (ptrdiff_t)sizeof(int));
  long *lp = (long *)a;
  printf("%td\n", (char *)(lp + 1) - (char *)lp);
  return 0;
}
