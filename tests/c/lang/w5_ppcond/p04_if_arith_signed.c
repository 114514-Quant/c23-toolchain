// FEATURES: pp.if-arith
// MODE: run
// C23 6.10.1: #if arithmetic is done on intmax_t with 6.5.5 semantics
#include <stdio.h>
int main(void) {
  int ok = 1;
#if -1 < 0
#else
  ok = 0;
#endif
#if (9223372036854775807 / 3) == 3074457345618258602
#else
  ok = 0;
#endif
#if (1 << 62) == 4611686018427387904
#else
  ok = 0;
#endif
#if (-7 / 2) == -3 && (-7 % 2) == -1
#else
  ok = 0;
#endif
  printf("%d\n", ok);
  return 0;
}
