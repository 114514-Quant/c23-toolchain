// FEATURES: lang.type.nan-inf
// MODE: run
// infinity: comparisons and arithmetic
#include <stdio.h>
#include <float.h>

int main(void) {
  double inf = __builtin_inf();
  printf("%d\n", inf == inf);
  printf("%d\n", inf > DBL_MAX);
  printf("%d\n", -inf < -DBL_MAX);
  printf("%d\n", inf > 1e308);
  printf("%d\n", (int)(inf + 1.0 == inf));
  printf("%d\n", (int)(inf * 2.0 == inf));
  printf("%d\n", (int)(inf - 1.0 == inf));
  printf("%d\n", (int)(inf / 2.0 == inf));
  printf("%d\n", (int)(1.0 / inf == 0.0));
  printf("%d\n", (int)(-1.0 / inf == 0.0));
  printf("%d\n", (int)(-1.0 / inf < 0.0));
  printf("%d\n", (int)(inf - inf != inf)); /* NaN */
  printf("%d\n", (int)(inf / inf != inf)); /* NaN */
  printf("%d\n", (int)(0.0 * inf != 0.0)); /* NaN */
  printf("%d\n", (int)(DBL_MAX * 2.0 == inf)); /* overflow */
  return 0;
}
