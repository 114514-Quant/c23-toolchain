// FEATURES: lang.expr.assign
/* pointer assignment: null pointer constant, void* round trip */
#include <stdio.h>
int main(void) {
  int x = 1, y = 2;
  int *p;
  p = &x;
  printf("%d\n", *p);
  p = &y;
  printf("%d\n", *p);
  p = 0;
  printf("%d\n", p == 0);
  void *v = p;
  int *q = v;
  printf("%d\n", q == 0);
  return 0;
}
