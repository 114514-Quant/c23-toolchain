// FEATURES: lang.type.promotion
// MODE: run
#include <stdio.h>
int main(void) {
  short s = 32767;
  printf("%d\n", s + s);              /* 65534, int */
  printf("%d\n", (short)(s + s));     /* -2 */
  printf("%d\n", (int)sizeof(s + s)); /* 4 */
  short t = -32768;
  printf("%d\n", t - 1);              /* -32769, int */
  printf("%d\n", (short)(t - 1));     /* 32767 */
  return 0;
}
