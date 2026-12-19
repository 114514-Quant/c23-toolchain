// FEATURES: lang.atomic.builtins
// MODE: run
// Compound assignment operators lowered through the compare-exchange loop.
#include <stdio.h>
int main(void) {
  _Atomic int x = 6;
  x *= 7;
  x /= 2;
  x %= 4;
  printf("%d\n", x);
  _Atomic unsigned u = 20;
  u /= 3;
  printf("%u\n", u);
  return 0;
}
