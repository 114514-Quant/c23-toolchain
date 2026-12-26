// FEATURES: lang.expr.pointer-arith
// MODE: run
#include <stdio.h>
int main(void) {
  int a[10];
  int *p = a + 2, *q = a + 7;
  printf("%td %td\n", q - p, p - q);
  printf("%td\n", (a + 9) - p);
  printf("%td\n", (char *)(a + 2) - (char *)a);
  double d[3];
  printf("%td %td\n", &d[2] - d, (char *)&d[2] - (char *)d);
  return 0;
}
