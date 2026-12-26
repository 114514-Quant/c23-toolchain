// FEATURES: lang.expr.arith lang.type.promotion
// ORACLE: char/short promote to (signed) int in arithmetic
#include <stdio.h>
int main(void) {
  char c = 100;
  signed char sc = -100;
  short s = 30000;
  unsigned short us = 60000;
  printf("%d\n", c + c);
  printf("%d\n", sc + sc);
  printf("%d\n", s + s);
  printf("%d\n", us + us);
  printf("%d\n", c * 2);
  printf("%d\n", s * s);
  return 0;
}
