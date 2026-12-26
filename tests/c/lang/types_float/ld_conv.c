// FEATURES: lang.type.long-double lang.type.float-conv
// MODE: run
// long double <-> double / integer conversions
#include <stdio.h>

int main(void) {
  printf("%d\n", (int)3.9L);
  printf("%d\n", (int)-3.9L);
  printf("%lld\n", (long long)1e18L);
  printf("%lld\n", (long long)-1.5e18L);
  printf("%d\n", (int)((long double)7 == 7.0L));
  printf("%d\n", (int)((long double)3 == 3.0));
  /* long double -> double narrowing */
  printf("%d\n", (int)((double)2.5L == 2.5));
  printf("%d\n", (int)((double)1e300L == 1e300));
  printf("%d\n", (int)((double)0.1L == 0.1));
  /* int -> long double: exact up to 2^64 */
  printf("%d\n", (int)((long double)123456789 == 123456789.0L));
  printf("%d\n", (int)((long double)9007199254740993ll == 9007199254740993.0L));
  printf("%d\n", (int)((long double)18446744073709551615ull == 18446744073709551615.0L));
  printf("%llu\n", (unsigned long long)(long double)12345678901234567890ull);
  return 0;
}
