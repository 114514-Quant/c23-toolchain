// FEATURES: lang.expr.conditional
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 ? 2 : 3);
  printf("%d\n", 0 ? 2 : 3);
  printf("%d\n", 5 > 3 ? 10 : 20);
  printf("%d\n", 0 ? 10 : 20);
  int a = 1, b = 2;
  printf("%d\n", a < b ? a : b);
  return 0;
}
