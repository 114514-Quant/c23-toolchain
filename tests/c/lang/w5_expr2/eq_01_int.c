// FEATURES: lang.expr.equality
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 5 == 5);
  printf("%d\n", 5 != 5);
  printf("%d\n", 5 != 6);
  printf("%d\n", -1 == -1);
  printf("%d\n", 100 == 100u);
  printf("%d\n", -1 == 1u);
  printf("%d\n", -1 == 4294967295u);
  printf("%d\n", 1LL == 1);
  printf("%d\n", 'A' == 65);
  printf("%d\n", 0.0 == 0);
  printf("%d\n", 0.5 != 0);
  printf("%d\n", (2 == 2) == 1);
  return 0;
}
