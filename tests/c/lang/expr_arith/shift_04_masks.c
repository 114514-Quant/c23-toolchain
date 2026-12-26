// FEATURES: lang.expr.shift lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned m = (1u << 5) | (1u << 3) | (1u << 1);
  printf("%u\n", m);
  unsigned v = 0xABCDu;
  printf("%x\n", v >> 12);
  printf("%x\n", (v >> 8) & 0xF);
  printf("%x\n", (v >> 4) & 0xF);
  printf("%x\n", v & 0xF);
  unsigned x = 123u;
  printf("%u\n", (x << 2) + x);
  return 0;
}
