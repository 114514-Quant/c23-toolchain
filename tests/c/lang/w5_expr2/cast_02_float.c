// FEATURES: lang.expr.cast lang.type.float-conv
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* floating to integer truncates toward zero (C23 6.3.1.4) */
  printf("%d\n", (int)3.9);
  printf("%d\n", (int)-3.9);
  printf("%d\n", (int)0.5);
  printf("%d\n", (int)-0.5);
  printf("%d\n", (int)(2.75 + 0.25));
  printf("%ld\n", (long)2.0e9);
  printf("%d\n", (int)1.5e1f);
  /* 0.125 is exactly representable in float and double */
  double d = 0.125;
  float f = (float)d;
  printf("%d\n", (double)f == d);
  /* integer to floating, compared back */
  printf("%d\n", (double)7 == 7.0);
  printf("%d\n", (float)3 > 2.5);
  return 0;
}
