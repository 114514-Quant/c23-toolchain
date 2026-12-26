// FEATURES: lang.expr.assign
/* the assignment expression yields the value assigned, converted to the left type */
#include <stdio.h>
int main(void) {
  int x = 0, y = 0, z = 0;
  z = (x = 2) + (y = 3);
  printf("%d %d %d\n", x, y, z);
  int w = 10;
  printf("%d\n", w += 5);
  printf("%d\n", w);
  unsigned u = 0;
  printf("%u\n", u -= 1);
  return 0;
}
