// FEATURES: lang.type.bitint
// _BitInt(64) behaves like a 64-bit two's complement type
#include <stdio.h>
int main(void) {
  _BitInt(64) x = 1000000000000wb;
  printf("%lld\n", (long long)x);
  printf("%lld\n", (long long)(x / 1000000wb));
  printf("%d\n", (int)sizeof(_BitInt(64)));
  return 0;
}
