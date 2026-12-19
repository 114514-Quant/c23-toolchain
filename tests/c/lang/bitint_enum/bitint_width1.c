// FEATURES: lang.type.bitint lang.type.unsigned-wrap
// MODE: run
// ORACLE: clang
// Width-1 unsigned _BitInt (values 0..1) and width-2 signed _BitInt
// (values -2..1): the extreme ends of the 1..64 width range.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(1) x = 1uwb;
  printf("%u\n", (unsigned)(x + 1uwb));  // 1+1 mod 2 = 0
  printf("%u\n", (unsigned)(x * x));      // 1
  printf("%u %u\n", (unsigned)(x & x), (unsigned)(x ^ x)); // 1 0
  printf("%u %u\n", (unsigned)~x, (unsigned)~0uwb);        // 0 1
  x = 1;
  x++;
  printf("%u\n", (unsigned)x);            // 0
  x--;
  printf("%u\n", (unsigned)x);            // 1
  _BitInt(2) s = -2wb;
  printf("%d\n", (int)(s + 1wb));   // -1
  printf("%d\n", (int)(-1wb + 1wb)); // 0
  printf("%d\n", (int)(1wb - 1wb));  // 0
  printf("%d %d\n", (int)(s / 1wb), (int)(s % 2wb)); // -2 0
  printf("%d\n", (int)(-1wb % 2wb)); // -1
  return 0;
}
