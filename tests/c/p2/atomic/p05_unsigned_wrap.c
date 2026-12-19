// FEATURES: lang.atomic.builtins
// MODE: run
// _Atomic unsigned wraparound.
#include <stdio.h>
int main(void) {
  _Atomic unsigned u = 0;
  u--;
  printf("%u\n", u);
  _Atomic unsigned char uc = 250;
  uc += 10;
  printf("%u\n", uc);
  return 0;
}
