// FEATURES: lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned a = 0xF0F0u, b = 0x0FF0u;
  printf("%u\n", a & b);
  printf("%u\n", a | b);
  printf("%u\n", a ^ b);
  printf("%x\n", a & b);
  printf("%x\n", a | b);
  printf("%x\n", a ^ b);
  printf("%x\n", 0x1234u & 0xFFu);
  return 0;
}
