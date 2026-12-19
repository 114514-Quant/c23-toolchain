// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 40;
  int *p = &x;
  *p += 2;
  printf("%d %d\n", x, *p);
  int y = *p;
  printf("%d\n", y);
  return 0;
}
