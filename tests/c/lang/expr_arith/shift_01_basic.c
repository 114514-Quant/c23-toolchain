// FEATURES: lang.expr.shift
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%u\n", 1u << 10);
  printf("%u\n", 1u << 31);
  printf("%u\n", 3u << 30);
  printf("%u\n", 0xF0000000u >> 4);
  printf("%u\n", 12345u >> 8);
  printf("%d\n", 1 << 20);
  printf("%d\n", 123456789 >> 16);
  return 0;
}
