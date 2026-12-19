// FEATURES: lang.expr.pointer-arith lang.decl.array-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int m[2][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}};
  int (*q)[4] = m;
  printf("%d %d\n", q[0][0], q[1][3]);
  q++;
  printf("%d %d\n", q[0][0], (*q)[2]);
  int *p = &m[0][0] + 4;
  printf("%d\n", *p);
  return 0;
}
