// FEATURES: lang.expr.addr-deref lang.decl.pointer-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 7;
  int *p = &x;
  int **pp = &p;
  int ***ppp = &pp;
  ***ppp = ***ppp + 1;
  printf("%d %d %d\n", x, **pp, ***ppp);
  printf("%d\n", **pp == ***ppp && pp == &p && *ppp == pp);
  return 0;
}
