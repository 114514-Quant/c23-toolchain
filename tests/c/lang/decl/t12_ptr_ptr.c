// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 5;
  int *p = &x;
  int **pp = &p;
  int ***ppp = &pp;
  ***ppp = 42;
  printf("%d %d %d\n", x, **pp, ***ppp);
  return 0;
}
