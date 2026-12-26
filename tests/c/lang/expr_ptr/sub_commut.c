// FEATURES: lang.expr.subscript lang.expr.pointer-arith
// MODE: run
#include <stdio.h>
int main(void) {
  int a[4] = {5, 6, 7, 8};
  printf("%d %d\n", 2[a], a[2]);
  printf("%d %d\n", *(a + 3), 3[a]);
  printf("%d\n", 0[a]);
  return 0;
}
