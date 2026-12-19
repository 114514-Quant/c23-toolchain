// FEATURES: lang.expr.compound-assign
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned x = 0xF0;
  x &= 0x3C;
  printf("%x\n", x);
  x ^= 0xFF;
  printf("%x\n", x);
  x |= 0x03;
  printf("%x\n", x);
  return 0;
}
