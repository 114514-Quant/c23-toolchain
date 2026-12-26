// FEATURES: lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned a = 0xF0, b = 0x3C;
  printf("%x\n", a & b);
  printf("%x\n", 0x1234u & 0xFFu);
  printf("%d\n", 12 & 10);
  printf("%d\n", 0 & 5);
  return 0;
}
