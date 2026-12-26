// FEATURES: lang.type.int-conv
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", (char)300);         /* 44 */
  printf("%d\n", (char)-200);        /* 56 */
  printf("%d\n", (signed char)-129); /* 127 */
  printf("%d\n", (signed char)128);  /* -128 */
  printf("%d\n", (unsigned char)-1); /* 255 */
  printf("%d\n", (unsigned char)300); /* 44 */
  printf("%d\n", (short)70000);      /* 4464 */
  printf("%d\n", (short)32768);      /* -32768 */
  printf("%d\n", (short)-32769);     /* 32767 */
  return 0;
}
