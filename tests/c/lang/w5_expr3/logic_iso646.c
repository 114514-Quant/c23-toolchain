// FEATURES: lang.expr.logical
// ORACLE: any
/* iso646.h spellings of && and || */
#include <iso646.h>
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 and 2);
  printf("%d\n", 0 or 1);
  printf("%d\n", 0 and 0);
  printf("%d\n", 2 or 0);
  return 0;
}
