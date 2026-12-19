// FEATURES: lang.expr.logical
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 && 1);
  printf("%d\n", 1 && 0);
  printf("%d\n", 0 || 1);
  printf("%d\n", 0 || 0);
  printf("%d\n", !5);
  printf("%d\n", !0);
  /* precedence: && binds tighter than || */
  printf("%d\n", 1 || 0 && 0);
  printf("%d\n", (1 || 0) && 0);
  /* non-boolean operands */
  printf("%d\n", 3 && -2);
  printf("%d\n", 0.0 || 1);
  printf("%d\n", 2.5 && 0.0);
  return 0;
}
