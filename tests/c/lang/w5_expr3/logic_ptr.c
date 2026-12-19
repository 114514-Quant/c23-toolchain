// FEATURES: lang.expr.logical
/* pointers are scalar operands of && and || */
#include <stdio.h>
int main(void) {
  int x = 5;
  int *p = &x, *q = 0;
  printf("%d\n", p && 1);
  printf("%d\n", q && 1);
  printf("%d\n", q || 1);
  printf("%d\n", q || 0);
  printf("%d\n", !q);
  return 0;
}
