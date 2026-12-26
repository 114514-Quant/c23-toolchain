// FEATURES: lang.expr.conditional
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 10, b = 20;
  printf("%d\n", a > b ? a : b);        /* 20 */
  printf("%d\n", a < b ? a : b);        /* 10 */
  printf("%d\n", 1 ? 5 : 6);
  printf("%d\n", 0 ? 5 : 6);
  /* nested conditional */
  int x = 7;
  printf("%d\n", x < 0 ? -1 : (x == 0 ? 0 : 1));
  x = -3;
  printf("%d\n", x < 0 ? -1 : (x == 0 ? 0 : 1));
  x = 0;
  printf("%d\n", x < 0 ? -1 : (x == 0 ? 0 : 1));
  /* conditional as lvalue-ish use in expression */
  printf("%d\n", (a > b ? a : b) * 2);
  /* only one branch evaluated */
  int c = 0 ? 1/0 : 42;   /* 1/0 not evaluated: defined */
  printf("%d\n", c);
  return 0;
}
