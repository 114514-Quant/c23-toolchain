// FEATURES: lang.gnu.builtins
// ORACLE: gcc
#include <stdio.h>
#include <limits.h>
int main(void) {
  printf("%d\n", __builtin_ffs(0));
  printf("%d\n", __builtin_ffs(1));
  printf("%d\n", __builtin_ffs(0x10));
  printf("%d\n", __builtin_ffs(-8));
  printf("%d\n", __builtin_ffs(INT_MIN));
  printf("%d\n", __builtin_ffsl(0x100000000L));
  printf("%d\n", __builtin_ffsl(LONG_MIN));
  printf("%d\n", __builtin_ffsll(1LL << 40));
  printf("%d\n", __builtin_ffsll(0x8000000000000000LL));
  return 0;
}
