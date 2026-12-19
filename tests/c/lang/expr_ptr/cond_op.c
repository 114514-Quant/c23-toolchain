// FEATURES: lang.expr.cond-pointer-types lang.expr.conditional
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 5, y = 9;
  int *p = &x, *q = &y;
  int *m = x < y ? p : q;
  printf("%d\n", *m);
  int *n = 0 ? p : q;
  printf("%d\n", *n);
  int *z = x > 100 ? p : 0;
  printf("%d\n", z == 0);
  const char *s = 1 ? "yes" : "no";
  printf("%s\n", s);
  return 0;
}
