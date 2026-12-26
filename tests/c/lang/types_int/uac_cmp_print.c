// FEATURES: lang.type.uac
// MODE: compile
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d\n", -1 < 1u);              /* 0: -1 becomes UINT_MAX */
  printf("%d\n", -1 < 1);               /* 1 */
  printf("%d\n", -1L < 1u);             /* 1: long wins */
  printf("%d\n", -1 < 1ul);             /* 0: both unsigned long */
  printf("%d\n", 2 > 1u);               /* 1 */
  printf("%d\n", INT_MIN > 0u);         /* 1: INT_MIN becomes 2147483648u */
  printf("%d\n", 1u - 2u > 0);          /* 1: unsigned wrap */
  printf("%d\n", 0u - 1u == UINT_MAX);  /* 1 */
  printf("%d\n", -1 == 0xFFFFFFFFu);    /* 1 */
  printf("%d\n", (long)-1 < 1ul);       /* 0: -1L becomes ULONG_MAX */
  printf("%d\n", 2147483648u > INT_MAX); /* 1 */
  return 0;
}
