// FEATURES: lang.expr.arith lang.type.int-sizes
// ORACLE: long is 64-bit (LP64)
#include <stdio.h>
int main(void) {
  long a = 3000000000L;
  long b = 1000000000L;
  printf("%ld\n", a + b);
  printf("%ld\n", a - b);
  printf("%ld\n", a * 3);
  long long big = 9000000000LL;
  printf("%lld\n", big / 7);
  printf("%lld\n", big % 7);
  return 0;
}
