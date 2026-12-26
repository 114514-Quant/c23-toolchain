// FEATURES: lang.expr.compound-assign lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 10;
  x += 5;  printf("%d\n", x);
  x -= 3;  printf("%d\n", x);
  x *= 2;  printf("%d\n", x);
  x /= 4;  printf("%d\n", x);
  x %= 4;  printf("%d\n", x);
  /* compound assignment yields the new value */
  int y = (x += 7);
  printf("%d %d\n", x, y);
  /* with expressions on the rhs */
  int a = 1, b = 2;
  a += b * 3;
  printf("%d\n", a);
  /* negative division/modulo */
  int n = -7;
  n /= 2;  printf("%d\n", n);   /* -3 */
  n = -7;
  n %= 3;  printf("%d\n", n);   /* -1 */
  return 0;
}
