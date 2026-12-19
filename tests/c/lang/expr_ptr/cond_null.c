// FEATURES: lang.expr.cond-pointer-types lang.type.void-ptr
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 42;
  int *p = &x;
  int *t = p ? p : 0;
  printf("%d\n", *t);
  int *u = 0 ? p : (int *)0;
  printf("%d\n", u == 0);
  void *v = p;
  int *w = p ? (int *)v : 0;
  printf("%d\n", *w);
  return 0;
}
