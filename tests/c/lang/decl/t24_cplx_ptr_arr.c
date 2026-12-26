// FEATURES: lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[3] = {1, 2, 3};
  int (*p)[3] = &a;
  (*p)[1] = 20;
  printf("%d %d %zu\n", (*p)[0], (*p)[2], sizeof *p);
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int (*q)[3] = m + 1;
  printf("%d\n", (*q)[2]);
  return 0;
}
