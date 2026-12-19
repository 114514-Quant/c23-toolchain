// FEATURES: lang.type.enum-fixed lang.type.promotion
// MODE: run
// ORACLE: gcc
// Integer promotion of fixed-underlying enums follows the underlying type:
// small types promote to int; unsigned int and long long do not.
#include <stdio.h>

enum E : unsigned char { A = 200 };
enum U32 : unsigned int { B = 4000000000u };
enum LL : long long { C = -5 };

int main(void) {
  enum E e = A;
  printf("%d\n", _Generic(e + 0, int: 1, default: 0));   // promotes to int
  printf("%d\n", e + 100);                               // 300, no 8-bit wrap
  printf("%d\n", (int)sizeof(e + 0));
  enum U32 f = B;
  printf("%d\n", _Generic(f + 0u, unsigned int: 1, default: 0)); // stays unsigned int
  printf("%u\n", f + 1000000000u);   // 5000000000 mod 2^32 = 705032704
  enum LL c = C;
  printf("%d\n", _Generic(c + 0, long long: 1, default: 0));     // stays long long
  printf("%lld\n", (long long)(c * 3));  // -15
  return 0;
}
