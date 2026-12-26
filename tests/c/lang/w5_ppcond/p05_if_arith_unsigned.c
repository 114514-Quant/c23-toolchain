// FEATURES: pp.if-unsigned
// MODE: run
// C23 6.10.1: unsigned operands switch #if arithmetic to uintmax_t
#include <stdio.h>
int main(void) {
  int ok = 1;
#if (0u - 1) > 0
#else
  ok = 0;
#endif
#if (0u - 1) == 18446744073709551615u
#else
  ok = 0;
#endif
#if -1 < 0
#else
  ok = 0;
#endif
  printf("%d\n", ok);
  return 0;
}
