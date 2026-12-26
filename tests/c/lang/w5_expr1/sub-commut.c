// FEATURES: lang.expr.subscript
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *p = a + 1;
  /* E1[E2] is *((E1)+(E2)): the operands may be swapped */
  printf("%d %d %d %d\n", 1[a], p[1], *(a + 2), (-1)[p + 1]);
  return 0;
}
