// FEATURES: lang.type.promotion
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%zu\n", sizeof(1 << 1));        /* 4 */
  printf("%zu\n", sizeof((char)1 << 1));  /* 4 */
  printf("%zu\n", sizeof(1u << 1));       /* 4 */
  printf("%zu\n", sizeof(1L << 1));       /* 8 */
  printf("%zu\n", sizeof(1ull << 1));     /* 8 */
  printf("%d\n", 1 << 30);                /* 1073741824 */
  printf("%u\n", 1u << 31);               /* 2147483648 */
  printf("%u\n", 3u << 30);               /* 3221225472 */
  printf("%llu\n", 1ull << 63);           /* 9223372036854775808 */
  printf("%u\n", 0xFFFFFFFFu >> 28);      /* 15 */
  printf("%u\n", 0x80000000u >> 31);      /* 1 */
  printf("%d\n", (unsigned char)0xFF << 8); /* 65280, int */
  printf("%u\n", 0xFFu << 24);            /* 4278190080 */
  printf("%lld\n", 1ll << 62);            /* 4611686018427387904 */
  return 0;
}
