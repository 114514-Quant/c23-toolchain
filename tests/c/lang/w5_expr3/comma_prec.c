// FEATURES: lang.expr.comma
/* comma has the lowest precedence: x = 1, 2 assigns 1 to x */
#include <stdio.h>
int main(void) {
  int x, y;
  x = 1, 2;
  printf("%d\n", x);
  y = (1, 2) + 3;
  printf("%d\n", y);
  int z = (1, 2, 3) + (4, 5);
  printf("%d\n", z);
  return 0;
}
