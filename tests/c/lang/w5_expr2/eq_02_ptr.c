// FEATURES: lang.expr.equality lang.type.void-ptr
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 1, y = 2;
  int *p = &x, *q = &x, *r = &y;
  printf("%d\n", p == q);
  printf("%d\n", p == r);
  printf("%d\n", p != r);
  printf("%d\n", p == &x);
  /* null pointer constants */
  printf("%d\n", p == (int *)0);
  printf("%d\n", (int *)0 == (int *)0);
  printf("%d\n", p == 0);
  printf("%d\n", (void *)0 == (int *)0);
  int a[3];
  printf("%d\n", &a[0] == a);
  printf("%d\n", &a[2] == a + 2);
  return 0;
}
