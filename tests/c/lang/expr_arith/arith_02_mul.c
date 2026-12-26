// FEATURES: lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 6 * 7);
  printf("%d\n", -6 * 7);
  printf("%d\n", -6 * -7);
  printf("%d\n", 100000 * 1000);
  printf("%lld\n", 3000000000LL * 3);
  return 0;
}
