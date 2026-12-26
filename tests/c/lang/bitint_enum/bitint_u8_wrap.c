// FEATURES: lang.type.bitint lang.type.unsigned-wrap lang.expr.arith
// MODE: run
// ORACLE: clang
// unsigned _BitInt(8) arithmetic is modular: results wrap mod 2^8.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(8) a = 255;
  unsigned _BitInt(8) b = 1;
  unsigned _BitInt(8) z = 0;
  unsigned _BitInt(8) s = 16;
  unsigned _BitInt(8) t = 17;
  printf("%u\n", (unsigned)(a + b));   // 255+1 = 256 mod 256 = 0
  printf("%u\n", (unsigned)(a * 2uwb)); // 510 mod 256 = 254
  printf("%u\n", (unsigned)(z - a));   // 0-255 wraps to 1
  z -= 1uwb;                            // 0-1 wraps to 255
  printf("%u\n", (unsigned)z);
  printf("%u\n", (unsigned)(s * s));   // 256 mod 256 = 0
  printf("%u\n", (unsigned)(t * t));   // 289 mod 256 = 33
  printf("%u %u\n", (unsigned)(a / 3uwb), (unsigned)(a % 7uwb));
  printf("%u\n", (unsigned)(200uwb + 100uwb)); // 300 mod 256 = 44
  return 0;
}
