// FEATURES: lang.expr.subscript
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5] = {0, 1, 2, 3, 4};
  int *m = a + 3;
  int *e = a + 5; /* one past the last element: defined */
  printf("%d %d %d\n", m[-1], m[-3], (int)(e - a));
  return 0;
}
