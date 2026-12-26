// FEATURES: lang.type.promotion
// MODE: run
#include <stdio.h>
int main(void) {
  char c = 100;
  unsigned char u = 200;
  unsigned short s = 65535;
  printf("%d\n", c + c);           /* 200, int arithmetic */
  printf("%d\n", u + u);           /* 400 */
  printf("%d\n", s * 2);           /* 131070 */
  printf("%zu\n", sizeof(c + c));  /* 4 */
  printf("%zu\n", sizeof(u + u));  /* 4 */
  printf("%d\n", (char)(c + c));   /* back to char: -56 */
  return 0;
}
