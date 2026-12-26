// FEATURES: lang.expr.shift lang.type.promotion
// ORACLE: small unsigned types promote to int before shifting
#include <stdio.h>
int main(void) {
  unsigned char uc = 0xFF;
  printf("%d\n", uc << 4);
  unsigned long ul = 1UL << 40;
  printf("%lu\n", ul);
  printf("%llu\n", 1ULL << 62);
  unsigned short us = 0xABCD;
  printf("%d\n", us >> 8);
  printf("%d\n", (int)(unsigned char)(uc << 4));
  return 0;
}
