// cg07: unsigned _BitInt(8) multiplication is modular (wraps mod 2^8) and is
// selected as a 32-bit multiply followed by a truncation — never as the
// non-existent `imulb` form (GNU as rejects it).
// CHECKED AGAINST: gcc 13 (same program, same output).
// FEATURES: lang.type.bitint lang.type.unsigned-wrap lang.expr.arith
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned _BitInt(8) a = 16;
  unsigned _BitInt(8) b = 17;
  unsigned _BitInt(8) c = 255;
  unsigned _BitInt(8) d = 3;
  printf("%u\n", (unsigned)(a * b));    /* 272 mod 256 = 16 */
  printf("%u\n", (unsigned)(c * d));    /* 765 mod 256 = 253 */
  printf("%u\n", (unsigned)(c * 2uwb)); /* 510 mod 256 = 254 */
  a *= a;                               /* 16*16 = 256 mod 256 = 0 */
  printf("%u\n", (unsigned)a);
  return 0;
}
