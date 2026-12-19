// FEATURES: lang.decl.typedef lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
static int m2[2][3] = {{1, 2, 3}, {4, 5, 6}};
typedef int (*arr3p)[3];
int main(void) {
  arr3p p = m2;
  printf("%d %d\n", p[1][0], (*p)[2]);
  return 0;
}
