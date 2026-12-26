// FEATURES: lang.type.double-arith lang.type.int-conv
// MODE: run
// mixing integer and double arithmetic
#include <stdio.h>

int main(void) {
  int i = 7;
  double d = 2.0;
  printf("%d\n", (int)(i / d == 3.5));
  printf("%d\n", (int)(i / 2 == 3));
  printf("%d\n", (int)(i / 2.0 == 3.5));
  printf("%d\n", (int)(7 / 2.0 == 3.5));
  printf("%d\n", (int)(i * 1.0 == 7.0));
  printf("%d\n", (int)(i + 0.5 == 7.5));
  printf("%d\n", (int)(i - 0.5 == 6.5));
  unsigned u = 4000000000u;
  printf("%d\n", (int)(u + 0.0 == 4000000000.0));
  printf("%d\n", (int)(u / 2 == 2000000000u));
  printf("%d\n", (int)(u / 2.0 == 2000000000.0));
  long l = 1234567890123L;
  printf("%d\n", (int)(l * 1.0 == 1234567890123.0));
  printf("%d\n", (int)(l / 1000.0 == 1234567890.123));
  char c = 100;
  printf("%d\n", (int)(c * 1.5 == 150.0));
  printf("%d\n", (int)(c / 4.0 == 25.0));
  short s = -3;
  printf("%d\n", (int)(s * 2.5 == -7.5));
  return 0;
}
