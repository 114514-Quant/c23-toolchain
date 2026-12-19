// FEATURES: lang.decl.pointer-declarator lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[4] = {10, 20, 30, 40};
  int *p = a + 1;
  printf("%d %d\n", *p, p[2]);
  p = &a[3];
  printf("%d\n", *p);
  return 0;
}
