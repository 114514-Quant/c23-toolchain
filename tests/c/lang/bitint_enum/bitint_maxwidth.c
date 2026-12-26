// FEATURES: libc.limits.BITINT_MAXWIDTH lang.type.bitint
// MODE: run
// ORACLE: none
// BITINT_MAXWIDTH from <limits.h> is 65535 (matching GCC 14; clang-15 caps at 128)
// and _BitInt(BITINT_MAXWIDTH) is the widest supported _BitInt.
#include <limits.h>
#include <stdio.h>

int main(void) {
  printf("%d\n", BITINT_MAXWIDTH);
  printf("%d\n", (int)sizeof(_BitInt(BITINT_MAXWIDTH)));
  printf("%d\n", (int)sizeof(unsigned _BitInt(BITINT_MAXWIDTH)));
  unsigned _BitInt(64) x = 18446744073709551615uwb;
  printf("%d\n", x + 1uwb == 0uwb);
  _BitInt(BITINT_MAXWIDTH) y = -9223372036854775807wb - 1;
  printf("%lld\n", (long long)y);
  return 0;
}
