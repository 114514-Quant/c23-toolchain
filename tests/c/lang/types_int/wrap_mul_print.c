// FEATURES: lang.type.unsigned-wrap
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%u\n", 0x10000u * 0x10000u); /* 0 */
  printf("%u\n", 0xFFFFFFFFu * 2u);    /* 4294967294 */
  printf("%u\n", 0x80000000u * 2u);    /* 0 */
  printf("%u\n", 0x40000000u * 4u);    /* 0 */
  printf("%u\n", 0x30000000u * 8u);    /* 2147483648 */
  return 0;
}
