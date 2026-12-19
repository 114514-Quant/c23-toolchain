// FEATURES: lang.type.uac
// MODE: compile
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%u\n", 0u - 1u);            /* 4294967295 */
  printf("%u\n", -1 + 1u);            /* 0 */
  printf("%lu\n", 0ul - 1ul);         /* 18446744073709551615 */
  printf("%ld\n", 1u + (-1L));        /* 0: unsigned converts to long */
  printf("%lu\n", (unsigned long)(long)-1); /* 18446744073709551615 */
  printf("%u\n", 2147483647u + 1u);   /* 2147483648 */
  printf("%u\n", 0x80000000u);        /* 2147483648 */
  printf("%ld\n", 1L + 1u);           /* 2 */
  printf("%lu\n", 1UL - 2UL);         /* 18446744073709551615 */
  return 0;
}
