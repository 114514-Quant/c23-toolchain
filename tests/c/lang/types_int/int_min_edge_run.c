// FEATURES: lang.type.int-conv
// MODE: run
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d\n", INT_MIN == -INT_MAX - 1);       /* 1 */
  printf("%ld\n", (long)INT_MIN - 1);            /* -2147483649, long arithmetic */
  printf("%lld\n", (long long)(unsigned int)INT_MIN); /* 2147483648 */
  printf("%u\n", (unsigned int)INT_MIN);          /* 2147483648 */
  printf("%d\n", INT_MAX);                        /* 2147483647 */
  return 0;
}
