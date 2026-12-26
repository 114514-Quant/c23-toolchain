// FEATURES: lang.type.enum-fixed lang.decl.enum
// MODE: run
// ORACLE: gcc
// Enumerator values across the full range of each fixed underlying type.
#include <stdio.h>

enum E : unsigned char { A = 255 };
enum F : long long { B = -9223372036854775807LL - 1 };
enum G : unsigned long long { C = 18446744073709551615ULL };
enum H : signed char { D = -128 };
enum I : short { E2 = -32768 };
enum J : unsigned short { F2 = 65535 };

int main(void) {
  printf("%d\n", A);
  printf("%lld\n", (long long)B);
  printf("%llu\n", (unsigned long long)C);
  printf("%d %d\n", D, E2);
  printf("%u\n", (unsigned)F2);
  printf("%d %d\n", A == 255, D == -128);
  return 0;
}
