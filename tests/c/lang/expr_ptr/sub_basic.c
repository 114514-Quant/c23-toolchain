// FEATURES: lang.expr.subscript lang.decl.array-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int a[5] = {10, 20, 30, 40, 50};
  printf("%d %d %d\n", a[0], a[2], a[4]);
  a[1] = 21;
  printf("%d\n", a[1]);
  a[3] += 5;
  printf("%d\n", a[3]);
  int i = 2;
  printf("%d %d\n", a[i], a[2 * i]);
  return 0;
}
