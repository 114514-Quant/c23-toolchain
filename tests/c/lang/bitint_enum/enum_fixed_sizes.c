// FEATURES: lang.type.enum-fixed lang.expr.sizeof lang.decl.alignof
// MODE: run
// ORACLE: gcc
// Fixed underlying types of every standard width: the enum's size and
// alignment match the underlying type exactly.
#include <stdio.h>

enum S8 : signed char { C1 = -100 };
enum S16 : short { C2 = -30000 };
enum U16 : unsigned short { C3 = 60000 };
enum I32 : int { C4 = -2000000000 };
enum U32 : unsigned int { C5 = 4000000000u };
enum LL64 : long long { C6 = -9223372036854775807LL };
enum ULL64 : unsigned long long { C7 = 18446744073709551615ULL };

int main(void) {
  printf("%zu %zu\n", sizeof(enum S8), _Alignof(enum S8));
  printf("%zu %zu\n", sizeof(enum S16), _Alignof(enum S16));
  printf("%zu %zu\n", sizeof(enum U16), _Alignof(enum U16));
  printf("%zu %zu\n", sizeof(enum I32), _Alignof(enum I32));
  printf("%zu %zu\n", sizeof(enum U32), _Alignof(enum U32));
  printf("%zu %zu\n", sizeof(enum LL64), _Alignof(enum LL64));
  printf("%zu %zu\n", sizeof(enum ULL64), _Alignof(enum ULL64));
  return 0;
}
