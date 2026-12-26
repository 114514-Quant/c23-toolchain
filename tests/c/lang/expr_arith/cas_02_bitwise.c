// FEATURES: lang.expr.compound-assign lang.expr.bitwise lang.expr.shift
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned u = 0xF0;
  u |= 0x0F;  printf("%x\n", u);   /* ff */
  u &= 0x3C;  printf("%x\n", u);   /* 3c */
  u ^= 0xFF;  printf("%x\n", u);   /* c3 */
  int i = 1;
  i <<= 6;    printf("%d\n", i);   /* 64 */
  i >>= 2;    printf("%d\n", i);   /* 16 */
  /* negative right shift is arithmetic (impl-defined, signed here) */
  int n = -64;
  n >>= 3;
  printf("%d\n", n);               /* -8 */
  /* compound assignment on char promotes then converts back */
  char c = 0x10;
  c <<= 2;
  printf("%d\n", c);              /* 64 */
  /* unsigned char wraps */
  unsigned char uc = 200;
  uc += 100;
  printf("%d\n", uc);             /* 44 */
  return 0;
}
