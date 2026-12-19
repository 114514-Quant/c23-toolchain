// FEATURES: lang.expr.assign
// MODE: run
// ORACLE: any
// 6.5.16.1: simple assignment converts the right operand to the left type
#include <stdio.h>
int main(void) {
  char c = 300;
  printf("%d\n", c);
  unsigned char uc = -1;
  printf("%d\n", uc);
  int i = 3.9;
  printf("%d\n", i);
  double d = 7 / 2;
  printf("%d\n", (int)d);
  double e = 7 / 2.0;
  printf("%d\n", (int)(e * 2));
  short sh = 70000;
  printf("%d\n", sh);
  return 0;
}
