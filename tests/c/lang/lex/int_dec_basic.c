// FEATURES: lang.lex.int-dec
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", 0, 7, 123, 2147483647);
  printf("%d %d\n", 2147483647 + 0, -2147483647 - 1);
  printf("%lld %llu\n", 9223372036854775807LL, 18446744073709551615ULL);
  return 0;
}
