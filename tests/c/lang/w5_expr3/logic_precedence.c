// FEATURES: lang.expr.logical
/* && binds tighter than || */
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 || 0 && 0);
  printf("%d\n", (1 || 0) && 0);
  printf("%d\n", 0 || 1 && 1);
  printf("%d\n", 1 && 1 || 0 && 0);
  printf("%d\n", 0 && 1 || 1);
  return 0;
}
