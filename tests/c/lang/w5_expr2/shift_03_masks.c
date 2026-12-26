// FEATURES: lang.expr.shift
// ORACLE: any
#include <stdio.h>
#include <limits.h>
int main(void) {
  unsigned x = 0xDEADBEEFu;
  printf("%u\n", (x >> 16) & 0xFFFFu);
  printf("%u\n", x & 0xFFFFu);
  printf("%u\n", (1u << 3) | (1u << 1));
  printf("%u\n", ~0u >> 28);
  printf("%u\n", (x << 4) >> 4);
  printf("%d\n", CHAR_BIT);
  printf("%d\n", (int)sizeof(unsigned) * CHAR_BIT);
  return 0;
}
