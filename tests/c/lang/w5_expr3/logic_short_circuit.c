// FEATURES: lang.expr.logical
// ORACLE: any
/* short circuit: the right operand is not evaluated unless needed */
#include <stdio.h>
static int calls;
static int t(void) { calls++; return 1; }
static int f(void) { calls++; return 0; }
int main(void) {
  int r;
  calls = 0;
  r = f() && t();
  printf("%d %d\n", r, calls);
  calls = 0;
  r = t() || f();
  printf("%d %d\n", r, calls);
  calls = 0;
  r = t() && t();
  printf("%d %d\n", r, calls);
  calls = 0;
  r = f() || f();
  printf("%d %d\n", r, calls);
  return 0;
}
