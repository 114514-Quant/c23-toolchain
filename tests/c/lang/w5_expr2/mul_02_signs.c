// FEATURES: lang.expr.div-mod
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* C23 6.5.5p6: a/b truncates toward zero, a%b has the sign of a */
  printf("%d\n", 7 / 2);
  printf("%d\n", -7 / 2);
  printf("%d\n", 7 / -2);
  printf("%d\n", -7 / -2);
  printf("%d\n", 7 % 2);
  printf("%d\n", -7 % 2);
  printf("%d\n", 7 % -2);
  printf("%d\n", -7 % -2);
  printf("%d\n", 1 / 3);
  printf("%d\n", -1 % 3);
  printf("%d\n", 100 / 7);
  printf("%d\n", 100 % 7);
  return 0;
}
