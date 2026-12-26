// FEATURES: lang.expr.comma
/* comma operator: value and type come from the right operand */
#include <stdio.h>
int main(void) {
  int x;
  x = (1, 2, 3);
  printf("%d\n", x);
  x = (5, 6);
  printf("%d\n", x);
  x = (7);
  printf("%d\n", x);
  return 0;
}
