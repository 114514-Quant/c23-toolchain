// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 1, y = 2;
  const int *p = &x;   /* pointer to const int */
  int *const q = &y;   /* const pointer to int */
  x = 10;
  printf("%d %d\n", *p, *q);
  p = &y;
  *q = 20;
  printf("%d %d\n", *p, *q);
  return 0;
}
