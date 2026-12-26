// FEATURES: lang.expr.div-mod
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 7 % 2);
  printf("%d\n", -7 % 2);
  printf("%d\n", 7 % -2);
  printf("%d\n", -7 % -2);
  printf("%d\n", 100 % 7);
  printf("%d\n", -100 % 7);
  return 0;
}
