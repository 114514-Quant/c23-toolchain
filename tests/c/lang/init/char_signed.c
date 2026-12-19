// FEATURES: lang.type.char-signed lang.init.scalar
// ORACLE: any
#include <stdio.h>
int main(void) {
  char c = -1;
  signed char sc = -128;
  unsigned char uc = 255;
  char z = 'z';
  printf("%d %d %u %d\n", c, sc, uc, z);
  printf("%d %d\n", c < 0, (int)(uc + c));
  return 0;
}
