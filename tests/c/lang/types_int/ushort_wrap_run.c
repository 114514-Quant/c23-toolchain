// FEATURES: lang.type.unsigned-wrap
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned short s = 65535;
  printf("%d\n", s + 1);                     /* 65536, int */
  printf("%d\n", (unsigned short)(s + 1));   /* 0 */
  printf("%d\n", (unsigned short)(s - 1));   /* 65534 */
  return 0;
}
