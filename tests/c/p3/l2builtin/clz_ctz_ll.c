// FEATURES: lang.gnu.builtins
// ORACLE: gcc
#include <stdio.h>
#include <limits.h>
int main(void) {
  printf("%d\n", __builtin_clzl(1UL));
  printf("%d\n", __builtin_clzl(ULONG_MAX));
  printf("%d\n", __builtin_clzll(1LL << 40));
  printf("%d\n", __builtin_clzll(0ULL) == 63 || __builtin_clzll(0ULL) == 64);
  printf("%d\n", __builtin_ctzl(0x100000000UL));
  printf("%d\n", __builtin_ctzll(1LL << 40));
  printf("%d\n", __builtin_popcountl(0xfffffffffffffff0UL));
  printf("%d\n", __builtin_popcountll(ULLONG_MAX));
  printf("%d\n", __builtin_parityl(0xf0f0f0f0f0f0f0f0UL));
  printf("%d\n", __builtin_parityll(0x7ULL));
  printf("%d\n", __builtin_parityll(ULLONG_MAX));
  return 0;
}
