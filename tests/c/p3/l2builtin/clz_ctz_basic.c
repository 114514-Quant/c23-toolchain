// FEATURES: lang.gnu.builtins
// ORACLE: gcc
#include <stdio.h>
#include <limits.h>
int main(void) {
  printf("%d\n", __builtin_clz(1));
  printf("%d\n", __builtin_clz(0x80000000u));
  printf("%d\n", __builtin_clz(UINT_MAX));
  printf("%d\n", __builtin_ctz(0x10));
  printf("%d\n", __builtin_ctz(1));
  printf("%d\n", __builtin_ctz(0x80000000u));
  printf("%d\n", __builtin_popcount(0xff));
  printf("%d\n", __builtin_popcount(0x1010));
  printf("%d\n", __builtin_popcount(UINT_MAX));
  printf("%d\n", __builtin_parity(7));
  printf("%d\n", __builtin_parity(0xf));
  printf("%d\n", __builtin_parity(UINT_MAX));
  /* signed arguments convert implicitly to the unsigned parameter type */
  printf("%d %d %d\n", __builtin_clz(-2147483648), __builtin_ctz(-16), __builtin_popcount(-1));
  return 0;
}
