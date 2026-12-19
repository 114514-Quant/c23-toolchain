// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  const int a[3] = {7, 8, 9};
  const int *p = a;
  printf("%d %d\n", a[1], p[2]);
  return 0;
}
