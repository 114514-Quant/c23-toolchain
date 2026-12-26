// FEATURES: lang.expr.compound-assign
/* /= and %=: truncate toward zero, remainder takes the sign of the dividend */
#include <stdio.h>
int main(void) {
  int x = -7;
  x /= 2;
  printf("%d\n", x);
  x = -7;
  x %= 2;
  printf("%d\n", x);
  x = 7;
  x /= -2;
  printf("%d\n", x);
  x = 7;
  x %= -2;
  printf("%d\n", x);
  return 0;
}
