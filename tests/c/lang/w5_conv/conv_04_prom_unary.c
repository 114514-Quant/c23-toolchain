// FEATURES: lang.type.promotion
// MODE: run
// ORACLE: any
// 6.5.2.2/6.5.3.2: unary +/- apply the integer promotions
#include <stdio.h>
int main(void) {
  signed char sc = -100;
  unsigned short us = 5;
  printf("%d\n", -sc);
  printf("%zu\n", sizeof(-sc));
  printf("%d\n", -us);
  printf("%zu\n", sizeof(-us));
  printf("%d\n", +sc);
  return 0;
}
