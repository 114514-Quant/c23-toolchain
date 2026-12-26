// FEATURES: lang.type.uac
// MODE: run
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d\n", 0u - 1u > 0);             /* 1 */
  printf("%d\n", (int)(0u - 1u) == -1);    /* 1 */
  printf("%d\n", 2147483648u > INT_MAX);   /* 1 */
  printf("%d\n", -1 + 0u == 4294967295u);  /* 1 */
  printf("%d\n", 1u - 2u == 4294967295u);  /* 1 */
  return 0;
}
