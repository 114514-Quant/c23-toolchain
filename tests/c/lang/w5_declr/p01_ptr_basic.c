// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 41;
  int *p = &x;
  *p = *p + 1;
  printf("%d %d\n", x, *p);
  return 0;
}
