// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int (a) = 5;
  int (b)[2] = {1, 2};
  int (*p)[2] = &b;
  printf("%d %d %d\n", a, b[1], (*p)[0]);
  return 0;
}
