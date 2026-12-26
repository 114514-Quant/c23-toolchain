// FEATURES: lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 17 + 25);
  printf("%d\n", 17 - 25);
  printf("%d\n", -17 - 25);
  printf("%d\n", 0 + 0);
  printf("%d\n", 1000000 + 1000000);
  printf("%ld\n", 2000000000L + 2000000000L);
  unsigned u = 4000000000u;
  printf("%u\n", u + 300000000u); /* wraps modulo 2^32 */
  printf("%d\n", 5 + -3);
  printf("%d\n", -5 - -3);
  return 0;
}
