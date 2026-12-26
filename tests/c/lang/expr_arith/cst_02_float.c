// FEATURES: lang.expr.cast lang.type.double-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* double -> int truncates toward zero */
  printf("%d\n", (int)3.99);
  printf("%d\n", (int)-3.99);
  printf("%d\n", (int)3.0);
  /* int -> double is exact */
  double d = (double)7 / 2;
  printf("%d\n", (int)d);            /* 3 */
  /* float <-> double */
  float f = (float)1.5;
  double g = (double)f + 1.0;
  printf("%d\n", (int)g);            /* 2 */
  /* comparisons after casts */
  printf("%d\n", (double)1 / 3 == 1.0 / 3.0);
  printf("%d\n", (int)(float)0.1 != (int)0.1);  /* both 0 */
  /* cast negative double to unsigned is UB if out of range; keep in range */
  printf("%d\n", (int)(int)-2.5);    /* -2 */
  return 0;
}
