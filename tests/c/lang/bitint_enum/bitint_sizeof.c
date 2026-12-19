// FEATURES: lang.type.bitint lang.expr.sizeof lang.decl.alignof
// MODE: run
// ORACLE: clang
// sizeof/_Alignof of _BitInt(N): storage is the smallest of 1/2/4/8 bytes
// that fits the width (BITINT_MAXWIDTH = 64).
#include <stdio.h>

int main(void) {
  printf("s2 %zu a2 %zu\n", sizeof(_BitInt(2)), _Alignof(_BitInt(2)));
  printf("s8 %zu a8 %zu\n", sizeof(_BitInt(8)), _Alignof(_BitInt(8)));
  printf("s9 %zu a9 %zu\n", sizeof(_BitInt(9)), _Alignof(_BitInt(9)));
  printf("s16 %zu a16 %zu\n", sizeof(_BitInt(16)), _Alignof(_BitInt(16)));
  printf("s17 %zu a17 %zu\n", sizeof(_BitInt(17)), _Alignof(_BitInt(17)));
  printf("s32 %zu a32 %zu\n", sizeof(_BitInt(32)), _Alignof(_BitInt(32)));
  printf("s33 %zu a33 %zu\n", sizeof(_BitInt(33)), _Alignof(_BitInt(33)));
  printf("s64 %zu a64 %zu\n", sizeof(_BitInt(64)), _Alignof(_BitInt(64)));
  printf("u1 %zu\n", sizeof(unsigned _BitInt(1)));
  printf("u33 %zu\n", sizeof(unsigned _BitInt(33)));
  printf("u64 %zu\n", sizeof(unsigned _BitInt(64)));
  return 0;
}
