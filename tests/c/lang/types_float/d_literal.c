// FEATURES: lang.lex.float-dec lang.lex.float-hex lang.lex.float-suffix
// MODE: run
// floating literal forms: decimal, hex, suffixes
#include <stdio.h>

int main(void) {
  printf("%d\n", (int)(1. == 1.0));
  printf("%d\n", (int)(.5 == 0.5));
  printf("%d\n", (int)(1e3 == 1000.0));
  printf("%d\n", (int)(1E-3 == 0.001));
  printf("%d\n", (int)(1.5e2 == 150.0));
  printf("%d\n", (int)(2.5f == 2.5));
  printf("%d\n", (int)(2.5L == 2.5));
  printf("%d\n", (int)(0x1p0 == 1.0));
  printf("%d\n", (int)(0x1.8p3 == 12.0));
  printf("%d\n", (int)(0x0.8p1 == 1.0));
  printf("%d\n", (int)(0x1p-1 == 0.5));
  printf("%d\n", (int)(0x10p4 == 256.0));
  printf("%d\n", (int)(0x1p-2 == 0.25));
  printf("%d\n", (int)(0x3.0p0 == 3.0));
  printf("%d\n", (int)(0x1.4p3 == 10.0));
  printf("%d\n", (int)(0x1p52 == 4503599627370496.0));
  printf("%d\n", (int)(0x1.0000000000001p0 > 1.0));
  printf("%d\n", (int)(0x1.fp3 == 15.5));
  printf("%d\n", (int)(0x1p-3f == 0.125f));
  printf("%d\n", (int)(0x1p4L == 16.0L));
  return 0;
}
