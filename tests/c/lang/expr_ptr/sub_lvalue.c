// FEATURES: lang.expr.subscript lang.expr.addr-deref
// MODE: run
#include <stdio.h>
int main(void) {
  int a[3] = {1, 2, 3};
  int *p = &a[1];
  *p = 9;
  printf("%d %d %d\n", a[0], a[1], a[2]);
  a[2]++;
  ++a[0];
  printf("%d %d %d\n", a[0], a[1], a[2]);
  printf("%td\n", &a[2] - &a[0]);
  return 0;
}
