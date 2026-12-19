// FEATURES: lang.expr.logical lang.expr.assign
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 4, b = 0;
  /* logical results are int 0/1 */
  int t = (a > 0) && (b == 0);
  printf("%d\n", t);
  /* assignment inside condition */
  int x = 0;
  if ((x = 3) && (x = x + 2))
    printf("%d\n", x);
  /* short circuit protects division */
  int d = 0;
  int y = (d != 0) && (10 / d > 1);
  printf("%d\n", y);
  /* ! of assignment value */
  int z = 0;
  printf("%d\n", !(z = 7));
  printf("%d\n", !!(z = 7));
  return 0;
}
