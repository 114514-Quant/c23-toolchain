// FEATURES: lang.expr.subscript
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5] = {10, 20, 30, 40, 50};
  int *p = a;
  printf("%d %d %d\n", a[2], p[3], 2[a]);
  return 0;
}
