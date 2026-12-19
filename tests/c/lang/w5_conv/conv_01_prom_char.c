// FEATURES: lang.type.promotion
// MODE: run
// ORACLE: any
// 6.3.1.1: char/signed char/unsigned char/short promote to int in arithmetic
#include <stdio.h>
int main(void) {
  char c = 100;
  signed char sc = -1;
  unsigned char uc = 200;
  short s = 30000;
  unsigned short us = 60000;
  printf("%zu\n", sizeof(c + c));
  printf("%zu\n", sizeof(s + s));
  printf("%zu\n", sizeof(+c));
  printf("%zu\n", sizeof(-us));
  printf("%d\n", uc + uc);
  printf("%d\n", us + us);
  printf("%d\n", sc * 2);
  printf("%d\n", c * 2);
  return 0;
}
