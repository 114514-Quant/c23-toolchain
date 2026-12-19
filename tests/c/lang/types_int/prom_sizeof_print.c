// FEATURES: lang.type.promotion
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%zu\n", sizeof((char)1 + (char)1));        /* 4 */
  printf("%zu\n", sizeof((short)1 + (short)1));      /* 4 */
  printf("%zu\n", sizeof((unsigned char)1 + (unsigned char)1)); /* 4 */
  printf("%zu\n", sizeof((unsigned short)1 + (unsigned short)1)); /* 4 */
  printf("%zu\n", sizeof(1 + 1u));                   /* 4 */
  printf("%zu\n", sizeof(1 + 1L));                   /* 8 */
  printf("%zu\n", sizeof(1u + 1L));                  /* 8 */
  printf("%zu\n", sizeof(1u + 1LL));                 /* 8 */
  printf("%zu\n", sizeof(1L + 1uL));                 /* 8 */
  printf("%zu\n", sizeof(1LL + 1ull));               /* 8 */
  printf("%zu\n", sizeof(+(char)1));                 /* 4 */
  printf("%zu\n", sizeof(-(char)1));                 /* 4 */
  printf("%zu\n", sizeof(~(unsigned char)1));        /* 4 */
  printf("%zu\n", sizeof(1 == 1));                   /* 4 */
  printf("%zu\n", sizeof(1 && 0));                   /* 4 */
  return 0;
}
