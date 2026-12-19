// FEATURES: lang.expr.assign
// ORACLE: any
/* simple assignment: value, chaining, assignment as an expression */
#include <stdio.h>
int main(void) {
  int a, b, c;
  a = b = c = 5;
  printf("%d %d %d\n", a, b, c);
  int x = (b = 3) + 1;
  printf("%d %d\n", x, b);
  int y = 0;
  y = a;
  printf("%d\n", y);
  return 0;
}
