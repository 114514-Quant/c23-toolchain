// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[2][2][2] = {{{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}};
  printf("%d %d %d\n", a[0][1][1], a[1][0][0], a[1][1][1]);
  return 0;
}
