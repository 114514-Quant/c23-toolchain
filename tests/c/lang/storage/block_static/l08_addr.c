// FEATURES: lang.decl.static-local lang.expr.addr-deref
// The address of a block-scope static object is stable across calls.
#include <stdio.h>
int *which(void) { static int s = 3; return &s; }
int main(void) {
  int *p1 = which();
  *p1 = 30;
  int *p2 = which();
  printf("%d\n", *p2);
  printf("%d\n", p1 == p2);
  return 0;
}
