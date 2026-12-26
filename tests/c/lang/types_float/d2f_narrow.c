// FEATURES: lang.type.float-conv
// MODE: run
// double -> float narrowing: rounds to nearest float
#include <stdio.h>
#include <float.h>

int main(void) {
  printf("%d\n", (int)((float)0.1 == 0.1f));
  printf("%d\n", (int)((float)0.5 == 0.5f));
  printf("%d\n", (int)((float)2.75 == 2.75f));
  printf("%d\n", (int)((float)(1.0 / 3.0) == 1.0f / 3.0f));
  printf("%d\n", (int)((float)16777217.0 == 16777216.0f));
  printf("%d\n", (int)((float)1e300 > FLT_MAX)); /* overflows to +inf */
  printf("%d\n", (int)((float)1e-300 == 0.0f));
  printf("%d\n", (int)((float)0.25 == 0.25f));
  printf("%lld\n", (long long)((double)(float)0.7 * 1.0e18));
  return 0;
}
