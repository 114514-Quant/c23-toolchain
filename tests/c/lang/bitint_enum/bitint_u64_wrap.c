// FEATURES: lang.type.bitint lang.type.unsigned-wrap
// MODE: run
// ORACLE: clang
// unsigned _BitInt(64) modular arithmetic at the 64-bit boundary.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(64) m = 18446744073709551615uwb;  // 2^64-1
  unsigned _BitInt(64) z = 0;
  printf("%llu\n", (unsigned long long)(m + 1uwb));  // wraps to 0
  printf("%llu\n", (unsigned long long)(z - 1uwb));  // wraps to 2^64-1
  printf("%llu\n", (unsigned long long)(m * m));      // (2^64-1)^2 mod 2^64 = 1
  printf("%llu\n", (unsigned long long)(m / 3uwb));  // 6148914691236517205
  printf("%llu\n", (unsigned long long)(m % 7uwb));  // 1
  unsigned _BitInt(64) half = 4294967296uwb;         // 2^32
  printf("%llu\n", (unsigned long long)(half * half)); // 2^64 mod 2^64 = 0
  printf("%d\n", m + 1uwb == 0uwb);
  return 0;
}
