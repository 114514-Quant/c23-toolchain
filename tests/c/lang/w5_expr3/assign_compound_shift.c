// FEATURES: lang.expr.compound-assign
/* <<=: and >>=: on unsigned, >> is a logical shift */
#include <stdio.h>
int main(void) {
  int x = 3;
  x <<= 4;
  printf("%d\n", x);
  x >>= 2;
  printf("%d\n", x);
  unsigned u = 0x80000000u;
  u >>= 4;
  printf("%x\n", u);
  return 0;
}
