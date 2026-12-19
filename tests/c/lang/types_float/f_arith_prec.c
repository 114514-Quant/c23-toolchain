// FEATURES: lang.type.float-arith
// MODE: run
// float precision: 24-bit significand, rounding effects
#include <stdio.h>

int main(void) {
  /* integers above 2^24 are not all representable */
  printf("%d\n", (int)(16777216.0f + 1.0f == 16777216.0f));
  printf("%d\n", (int)(16777218.0f + 1.0f == 16777220.0f));
  printf("%d\n", (int)(1.0f / 3.0f > 0.3333333f));
  printf("%d\n", (int)(1.0f / 3.0f < 0.3333334f));
  printf("%d\n", (int)(0.1f + 0.2f == 0.3f));
  printf("%d\n", (int)(0.1f + 0.7f == 0.8f));
  printf("%d\n", (int)(0.1f + 0.7f > 0.7999999f));
  printf("%d\n", (int)(100000006.0f == 100000008.0f));
  printf("%d\n", (int)(100000006.0f != 100000000.0f));
  printf("%d\n", (int)(1.0f / 3.0f * 3.0f == 1.0f));
  printf("%d\n", (int)(2.0f / 3.0f + 1.0f / 3.0f == 1.0f));
  printf("%d\n", (int)(1e9f == 1000000000.0f));
  printf("%d\n", (int)(1e9f + 1.0f == 1e9f));
  printf("%d\n", (int)(1e9f + 64.0f == 1e9f + 64.0f));
  printf("%d\n", (int)(1e9f + 64.0f == 1000000064.0f));
  return 0;
}
