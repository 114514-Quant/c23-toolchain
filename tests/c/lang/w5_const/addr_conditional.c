// FEATURES: lang.init.static-address lang.expr.conditional
// Conditional expressions as address constants
#include <stdio.h>
int a = 1, b = 2;
static int *p = 1 ? &a : &b;
static int *q = 0 ? &a : &b;
static const char *s = 1 ? "yes" : "no";
int main(void) {
  printf("%d %d %s\n", *p, *q, s);
  printf("%d %d\n", p == &a, q == &b);
  return 0;
}
