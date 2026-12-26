// FEATURES: lang.expr.equality lang.expr.cond-pointer-types
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 42;
  int *p = &x;
  int *n = 0;
  printf("%d\n", p == n);
  printf("%d\n", p != n);
  printf("%d\n", n == 0);
  printf("%d\n", p == &x);
  /* null pointer constant in conditionals */
  int *r = n ? &x : 0;
  printf("%d\n", r == 0);
  void *v = p;
  printf("%d\n", v == p);
  printf("%d\n", (void*)0 == n);
  return 0;
}
