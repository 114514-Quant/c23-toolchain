// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_clz(1));
  printf("%d\n", __builtin_clz(0x80000000));
  printf("%d\n", __builtin_ctz(0x10));
  printf("%d\n", __builtin_ctz(1));
  printf("%d\n", __builtin_clzll(1LL << 40));
  printf("%d\n", __builtin_ctzll(1LL << 40));
  printf("%d\n", __builtin_popcount(0xff));
  printf("%d\n", __builtin_popcount(0x1010));
  printf("%d\n", __builtin_popcountll(0xfffffffffffffff0L));
  printf("%d\n", __builtin_parity(7));
  printf("%d\n", __builtin_parity(0xf));
  return 0;
}
