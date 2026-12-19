// FEATURES: lang.expr.incdec
// ORACLE: any
#include <stdio.h>
int main(void) {
  double d = 1.5;
  d++;            /* 2.5 */
  float f = 0.5f;
  f++;            /* 1.5 */
  f--;            /* 0.5 */
  printf("%d %d %d\n", (int)(d * 2), (int)(f * 2), d > f);
  return 0;
}
