// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
#include <limits.h>
int main(void) {
  int r = 0;
  int o;
  o = __builtin_add_overflow(INT_MAX, 1, &r);
  printf("%d %d\n", o, r);
  o = __builtin_sub_overflow(INT_MIN, 1, &r);
  printf("%d %d\n", o, r);
  o = __builtin_mul_overflow(100000, 100000, &r);
  printf("%d %d\n", o, r);
  long lr = 0;
  o = __builtin_add_overflow(LONG_MAX, 1, &lr);
  printf("%d %ld\n", o, lr);
  o = __builtin_mul_overflow(1000000000L, 10, &lr);
  printf("%d %ld\n", o, lr);
  unsigned ur = 0;
  o = __builtin_add_overflow(UINT_MAX, 1, &ur);
  printf("%d %u\n", o, ur);
  o = __builtin_mul_overflow(0x10000u, 0x10000u, &ur);
  printf("%d %u\n", o, ur);
  return 0;
}
