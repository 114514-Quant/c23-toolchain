// FEATURES: lang.expr.bitwise
// ORACLE: any
/* & binds tighter than ^, ^ binds tighter than | (6.5.10-6.5.12 grammar) */
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 | 2 ^ 3);   /* 1 | (2^3) = 1 | 1 = 1 */
  printf("%d\n", (1 | 2) ^ 3); /* 3 ^ 3 = 0 */
  printf("%d\n", 4 & 2 ^ 1);   /* (4&2) ^ 1 = 0 ^ 1 = 1 */
  printf("%d\n", 4 & (2 ^ 1)); /* 4 & 3 = 0 */
  printf("%d\n", 0xF | 0x1 & 0x0); /* 0xF | (1&0) = 15 */
  return 0;
}
