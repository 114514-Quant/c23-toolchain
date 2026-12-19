// FEATURES: lang.expr.relational
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 3, b = 7;
  printf("%d\n", a < b);
  printf("%d\n", a > b);
  printf("%d\n", a <= b);
  printf("%d\n", a >= b);
  printf("%d\n", a <= 3);
  printf("%d\n", b >= 7);
  printf("%d\n", -5 < 2);
  printf("%d\n", 0 < -1);
  /* relational yields 0 or 1 */
  int r = (a < b) + (a > b) * 10;
  printf("%d\n", r);
  /* chained: (a < b) < 1 */
  printf("%d\n", (a < b) < 1);
  printf("%d\n", (a < b) < 2);
  return 0;
}
