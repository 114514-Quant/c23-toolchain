// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 7;
  int *p = &x;
  int **pp = &p;
  int ***ppp = &pp;
  ***ppp = ***ppp + 1;
  printf("%d %d %d\n", x, **pp, ***ppp);
  return 0;
}
