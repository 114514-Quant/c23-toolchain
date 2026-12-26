// FEATURES: lang.lex.bitint-suffix lang.type.bitint
// MODE: run
// ORACLE: clang
// Values of wb/uwb literals across the width range 1..64.
#include <stdio.h>

int main(void) {
  printf("%d %d %d %d\n", (int)127wb, (int)128wb, (int)255wb, (int)256wb);
  printf("%d %d %d\n", (int)-1wb, (int)-2wb, (int)0wb);
  printf("%lld %lld\n", (long long)2147483647wb, (long long)2147483648wb);
  printf("%lld\n", (long long)9223372036854775807wb);
  printf("%llu\n", (unsigned long long)18446744073709551615uwb);
  printf("%u %u %u\n", (unsigned)1uwb, (unsigned)255uwb, (unsigned)65535uwb);
  printf("%llu\n", (unsigned long long)4294967295uwb);
  printf("%d %d\n", (int)65535wb, (int)-32768wb);
  return 0;
}
