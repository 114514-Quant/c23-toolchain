// FEATURES: lang.expr.shift
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 << 5);
  printf("%d\n", 3 << 4);
  printf("%d\n", 255 >> 4);
  printf("%d\n", 1024 >> 5);
  printf("%u\n", 1u << 31);
  printf("%u\n", 4294967295u >> 16);
  printf("%d\n", (1 << 10) >> 5);
  printf("%lld\n", 1LL << 40);
  printf("%d\n", 7 << 0);
  printf("%d\n", 7 >> 0);
  return 0;
}
