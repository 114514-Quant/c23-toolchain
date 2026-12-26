// FEATURES: lang.expr.addr-deref lang.expr.subscript
// MODE: run
#include <stdio.h>
int main(void) {
  int a[4] = {5, 6, 7, 8};
  printf("%d %d\n", *a, *(a + 2));
  printf("%d %d\n", *a + 2, *(a + 1) + 1);
  printf("%d\n", *(&a[2]));
  int *p = &a[1];
  printf("%d %d\n", *p, p[1]);
  return 0;
}
