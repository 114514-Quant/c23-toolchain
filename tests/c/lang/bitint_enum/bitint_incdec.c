// FEATURES: lang.type.bitint lang.expr.incdec
// MODE: run
// ORACLE: clang
// Pre/post increment and decrement on unsigned _BitInt(10) wrap mod 2^10.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(10) u = 1023;   // max is 2^10-1
  printf("%u\n", (unsigned)u++);   // 1023
  printf("%u\n", (unsigned)u);    // 0
  printf("%u\n", (unsigned)++u);  // 1
  printf("%u\n", (unsigned)u--);  // 1
  printf("%u\n", (unsigned)u);    // 0
  printf("%u\n", (unsigned)--u);  // 1023
  u = 500;
  printf("%u\n", (unsigned)++u);  // 501
  printf("%u\n", (unsigned)u--);  // 501
  printf("%u\n", (unsigned)u);   // 500
  return 0;
}
