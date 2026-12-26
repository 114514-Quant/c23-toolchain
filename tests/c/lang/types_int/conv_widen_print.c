// FEATURES: lang.type.int-conv
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%lld\n", (long long)(int)-1);                     /* -1 */
  printf("%llu\n", (unsigned long long)(unsigned int)4294967295u); /* 4294967295 */
  printf("%lld\n", (long long)(unsigned int)4294967295u);   /* 4294967295 */
  printf("%lld\n", (long long)(unsigned short)65535);       /* 65535 */
  printf("%lld\n", (long long)(int)4294967295u);            /* -1 */
  printf("%lld\n", (long long)(unsigned char)255);          /* 255 */
  printf("%lld\n", (long long)(short)-2);                   /* -2 */
  return 0;
}
