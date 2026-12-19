// FEATURES: lang.type.nan-inf
// MODE: run
// NaN/infinity in float arithmetic
#include <stdio.h>
#include <float.h>

int main(void) {
  float nan = __builtin_nanf("");
  float inf = __builtin_inff();
  printf("%d\n", nan != nan);
  printf("%d\n", nan == nan);
  printf("%d\n", nan < 1.0f);
  printf("%d\n", nan >= 0.0f);
  printf("%d\n", inf > FLT_MAX);
  printf("%d\n", (int)(inf + 1.0f == inf));
  printf("%d\n", (int)(inf - inf != inf)); /* NaN */
  printf("%d\n", (int)(1.0f / inf == 0.0f));
  float x = nan * 0.0f;
  printf("%d\n", x != x);
  printf("%d\n", (int)(FLT_MAX * 2.0f == inf)); /* overflow to inf */
  printf("%d\n", (int)(-FLT_MAX * 2.0f == -inf));
  return 0;
}
