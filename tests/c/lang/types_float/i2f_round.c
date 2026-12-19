// FEATURES: lang.type.float-conv
// MODE: run
// int -> float rounds to nearest (24-bit significand); int -> double is exact up to 2^53
#include <stdio.h>

int main(void) {
  printf("%d\n", (int)((float)16777217 == 16777216.0f));
  printf("%d\n", (int)((float)16777219 == 16777220.0f));
  printf("%d\n", (int)((float)123456789 == 123456792.0f));
  printf("%d\n", (int)((float)-123456789 == -123456792.0f));
  printf("%d\n", (int)((float)33554431 == 33554432.0f));
  printf("%d\n", (int)((double)16777217 == 16777217.0));
  printf("%d\n", (int)((double)9007199254740993ll == 9007199254740992.0));
  printf("%d\n", (int)((double)9007199254740991ll == 9007199254740991.0));
  printf("%d\n", (int)((float)100 == 100.0f));
  printf("%d\n", (int)((float)-100 == -100.0f));
  return 0;
}
