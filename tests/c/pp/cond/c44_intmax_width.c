// FEATURES: pp.if-arith pp.if-unsigned
#include <stdio.h>
int main(void) {
#if 4294967296 > 0 && 4294967295 + 1 == 4294967296
  printf("w64\n");
#endif
#if 9223372036854775807 == 9223372036854775807
  printf("imax\n");
#endif
#if -1 < 0u
  printf("bad-cmp\n");
#else
  printf("u-cmp\n");
#endif
  return 0;
}
