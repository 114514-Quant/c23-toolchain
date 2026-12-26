// FEATURES: lang.type.int-sizes
// MODE: run
// 6.2.5 - integer limits (two's complement, LP64)
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d %d %u %d %d %ld %lld\n",
         CHAR_BIT, INT_MAX, UINT_MAX, INT_MIN, SHRT_MAX, LONG_MAX, LLONG_MAX);
  return 0;
}
