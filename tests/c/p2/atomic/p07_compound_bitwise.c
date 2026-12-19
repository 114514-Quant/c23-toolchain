// FEATURES: lang.atomic.builtins
// MODE: run
// Bitwise compound assignment on _Atomic int (direct RMW path).
#include <stdio.h>
int main(void) {
  _Atomic int x = 0xF0;
  x |= 0x0F;
  x &= 0x3C;
  x ^= 0xFF;
  printf("%d\n", x);
  _Atomic int y = 1;
  y <<= 4;
  y >>= 1;
  printf("%d\n", y);
  return 0;
}
