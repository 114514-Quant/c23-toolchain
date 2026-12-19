// FEATURES: lang.type.int-conv
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)(char)321);               /* 65 */
  printf("%d\n", (int)(unsigned char)(char)-1); /* 255 */
  printf("%ld\n", (long)(int)-1);               /* -1 */
  printf("%lu\n", (unsigned long)(int)-1);      /* 18446744073709551615 */
  printf("%lld\n", (long long)(unsigned)-1);    /* 4294967295 */
  return 0;
}
