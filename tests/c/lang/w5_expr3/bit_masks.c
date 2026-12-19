// FEATURES: lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned x = 0x2A; /* 42 */
  printf("%u\n", x & 1u);
  printf("%u\n", (x | 1u) & 1u);
  printf("%x\n", x & ~0xFu);
  printf("%x\n", x ^ 0xFFu);
  printf("%u\n", x ^ x);
  printf("%u\n", x & (x - 1)); /* clear lowest set bit: 0x28 */
  return 0;
}
