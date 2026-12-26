// FEATURES: lang.expr.div-mod
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 7 / 2);
  printf("%d\n", -7 / 2);
  printf("%d\n", 7 / -2);
  printf("%d\n", -7 / -2);
  printf("%d\n", 1 / 2);
  printf("%d\n", -1 / 2);
  return 0;
}
