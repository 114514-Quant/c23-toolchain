// FEATURES: lang.expr.compound-assign
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 100;
  x += 5;
  printf("%d\n", x);
  x -= 10;
  printf("%d\n", x);
  x *= 2;
  printf("%d\n", x);
  x /= 4;
  printf("%d\n", x);
  x %= 5;
  printf("%d\n", x);
  return 0;
}
