// FEATURES: lang.expr.bitwise
// ORACLE: any
/* xor swap: a^a==0 and a^0==a make the three-xor swap work */
#include <stdio.h>
int main(void) {
  unsigned a = 12, b = 34;
  a ^= b;
  b ^= a;
  a ^= b;
  printf("%u %u\n", a, b);
  unsigned x = 0xDEAD;
  printf("%x %x %x\n", x ^ x, x ^ 0, x ^ x ^ x);
  return 0;
}
