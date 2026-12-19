// FEATURES: lang.type.int-sizes
// MODE: run
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", SCHAR_MIN, SCHAR_MAX, UCHAR_MAX, CHAR_MAX);
  printf("%d %d %d %d\n", SHRT_MIN, SHRT_MAX, USHRT_MAX, CHAR_BIT);
  printf("%d %u\n", INT_MAX, UINT_MAX);
  printf("%d\n", INT_MIN);
  printf("%ld %lu\n", LONG_MAX, ULONG_MAX);
  printf("%ld\n", LONG_MIN);
  printf("%lld %llu\n", LLONG_MIN, ULLONG_MAX);
  return 0;
}
