// FEATURES: lang.expr.relational
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 < 2);
  printf("%d\n", 2 < 1);
  printf("%d\n", 2 <= 2);
  printf("%d\n", 3 > 2);
  printf("%d\n", 2 >= 3);
  printf("%d\n", -5 < 5);
  printf("%d\n", 10 > 10);
  printf("%d\n", 10 >= 10);
  /* C23 6.5.8p3: -1 converts to UINT_MAX when compared with 1u */
  printf("%d\n", -1 < 1u);
  printf("%d\n", 0u > 0);
  printf("%d\n", 2L < 3);
  printf("%d\n", 'a' < 'b');
  return 0;
}
