// FEATURES: lang.expr.bitwise
// ORACLE: bitwise complement
#include <stdio.h>
int main(void) {
  printf("%u\n", ~0u);
  printf("%u\n", ~1u);
  printf("%llu\n", ~0ULL);
  printf("%d\n", !!5);
  printf("%d\n", !!0);
  printf("%d\n", ~~7);
  unsigned x = 0xFFFFFFFFu;
  printf("%u\n", ~x);
  return 0;
}
