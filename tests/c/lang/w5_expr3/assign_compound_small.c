// FEATURES: lang.expr.compound-assign
/* compound assignment on small integer types converts back to the left type */
#include <stdio.h>
int main(void) {
  unsigned char c = 200;
  c += 100;
  printf("%u\n", c);
  unsigned short s = 65535;
  s += 2;
  printf("%u\n", s);
  c = 255;
  c *= 2;
  printf("%u\n", c);
  return 0;
}
