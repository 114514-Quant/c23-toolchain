// FEATURES: lang.init.scalar lang.type.int-sizes
#include <stdio.h>
int main(void) {
  long long mx = 9223372036854775807LL;
  unsigned long long umx = 18446744073709551615ULL;
  long long mn = -9223372036854775807LL - 1;
  long l = -5L;
  printf("%lld %llu %lld %ld\n", mx, umx, mn, l);
  printf("%lld\n", mx + mn);
  return 0;
}
