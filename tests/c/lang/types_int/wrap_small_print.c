// FEATURES: lang.type.unsigned-wrap
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned char c = 255;
  c = c + 1;
  printf("%d\n", (int)c); /* 0 */
  c = c - 1;
  printf("%d\n", (int)c); /* 255 */
  c = 200;
  c = c + 100;
  printf("%d\n", (int)c); /* 44 */
  unsigned short s = 65535;
  s = s + 1;
  printf("%d\n", (int)s); /* 0 */
  s = s - 1;
  printf("%d\n", (int)s); /* 65535 */
  s = 40000;
  s = s + 40000;
  printf("%d\n", (int)s); /* 14464 */
  return 0;
}
