// FEATURES: lang.expr.logical
// ORACLE: any
/* && and || yield int 0 or 1 */
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 && 2);
  printf("%d\n", 0 && 2);
  printf("%d\n", 1 && 0);
  printf("%d\n", 0 || 0);
  printf("%d\n", 0 || 3);
  printf("%d\n", 1 || 0);
  printf("%d\n", (2 > 1) && (3 > 2));
  return 0;
}
