// FEATURES: lang.lex.digit-sep
// ORACLE: host
#include <stdio.h>
int main(void) {
  int a = 1'000'000;
  int b = 0b1010'1010;
  int c = 0x1'F;
  double d = 1'000.5;
  printf("%d\n", a);
  printf("%d\n", b);
  printf("%d\n", c);
  printf("%d\n", (int)d);
  return 0;
}
