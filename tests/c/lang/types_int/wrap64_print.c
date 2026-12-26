// FEATURES: lang.type.unsigned-wrap
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%llu\n", 0ull - 1ull);                 /* 18446744073709551615 */
  printf("%llu\n", 18446744073709551615ull + 1); /* 0 */
  printf("%llu\n", 2ull * 9223372036854775808ull); /* 0 */
  printf("%llu\n", 0x8000000000000000ull >> 63); /* 1 */
  printf("%llu\n", 0xFFFFFFFF00000000ull >> 32); /* 4294967295 */
  printf("%llu\n", 0x100000000ull - 1);          /* 4294967295 */
  return 0;
}
