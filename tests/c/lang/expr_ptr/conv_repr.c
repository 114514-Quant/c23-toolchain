// FEATURES: lang.type.pointer-conv lang.expr.cast
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned u = 0x11223344u;
  unsigned char *b = (unsigned char *)&u;
  printf("%u %u %u %u\n", b[0], b[1], b[2], b[3]);
  long l = 1;
  char *lp = (char *)&l;
  printf("%d\n", *lp);
  return 0;
}
