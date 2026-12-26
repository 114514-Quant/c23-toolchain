// FEATURES: lang.type.float-arith
// MODE: run
// float comparisons and ordering
#include <stdio.h>
#include <float.h>

int main(void) {
  float a = 1.5f, b = 2.5f;
  printf("%d\n", (int)(a < b));
  printf("%d\n", (int)(a > b));
  printf("%d\n", (int)(a <= 1.5f));
  printf("%d\n", (int)(a >= 1.5f));
  printf("%d\n", (int)(a == 1.5f));
  printf("%d\n", (int)(a != 1.5f));
  printf("%d\n", (int)(a != b));
  /* int-float comparisons */
  printf("%d\n", (int)(1 < 1.5));
  printf("%d\n", (int)(2 > 1.5f));
  printf("%d\n", (int)(-1 == -1.0));
  printf("%d\n", (int)(3UL > 2.9));
  printf("%d\n", (int)(0.5f == 0.5));
  /* values not representable in float still compare correctly as double */
  printf("%d\n", (int)(16777217.0 > 16777216.0));
  printf("%d\n", (int)(0.1f + 0.2f == 0.3f));
  printf("%d\n", (int)(FLT_MIN / 2.0f > 0.0f && FLT_MIN / 2.0f < FLT_MIN));
  return 0;
}
