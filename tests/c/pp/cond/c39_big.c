// FEATURES: pp.if-arith pp.if-unsigned
#include <stdio.h>
int main(void) {
#if 9223372036854775807 > 0
  printf("i1\n");
#endif
#if 18446744073709551615u > 0
  printf("i2\n");
#endif
#if (1 << 31) == 2147483648
  printf("i3\n");
#endif
#if (1 << 62) > 0
  printf("i4\n");
#endif
  return 0;
}
