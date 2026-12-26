/* r05: plain char arithmetic without any asm — the byte-width repair also
   fires on ordinary C code when both operands of a byte add/sub land in
   registers; this guards against the repair regressing it. */
// FEATURES: lang.type.char-signed lang.expr.arith
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  signed char a = -100;
  unsigned char b = 200;
  signed char c = 120;
  unsigned char d = 255;
  a = (signed char)(a + 50);   /* -50 */
  b = (unsigned char)(b + 100);/* 300 -> 44 */
  c = (signed char)(c + 10);   /* 130 -> -126 */
  d = (unsigned char)(d + 1);  /* 256 -> 0 */
  printf("%d %u %d %u\n", a, (unsigned)b, c, (unsigned)d);
  return 0;
}
