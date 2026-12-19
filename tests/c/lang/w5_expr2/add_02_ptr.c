// FEATURES: lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[6] = {10, 20, 30, 40, 50, 60};
  int *p = a;
  printf("%d\n", *p);
  printf("%d\n", *(p + 3));
  printf("%d\n", p[2]);
  p += 4;
  printf("%d\n", *p);
  p = p - 2;
  printf("%d\n", *p);
  printf("%d\n", *(a + 5) - *(a + 1));
  /* one past the last element is valid to form and compare */
  int *e = a + 6;
  printf("%td\n", e - a);
  printf("%d\n", e == a + 6);
  printf("%d\n", *(e - 1));
  return 0;
}
