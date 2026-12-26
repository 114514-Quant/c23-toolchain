// FEATURES: lang.type.double-arith
// MODE: run
// exact division by powers of two; binary fractions
#include <stdio.h>

int main(void) {
  printf("%d\n", 1.0 / 8.0 == 0.125);
  printf("%d\n", 1.0 / 2.0 == 0.5);
  printf("%d\n", 3.0 / 8.0 == 0.375);
  printf("%d\n", 1.0 / 1024.0 == 0.0009765625);
  printf("%d\n", 7.0 / 4.0 == 1.75);
  printf("%d\n", 1.0 / 3.0 > 0.333333333333333);
  printf("%d\n", 1.0 / 3.0 < 0.3333333333333334);
  printf("%d\n", 2.0 / 3.0 < 0.6666666666666667);
  printf("%d\n", 1.0 / 5.0 == 0.2);
  printf("%d\n", 0.2 * 5.0 == 1.0);
  printf("%d\n", 1.0 / 10.0 == 0.1);
  printf("%d\n", 0.1 + 0.1 + 0.1 == 0.3);
  printf("%d\n", 0.5 + 0.125 == 0.625);
  printf("%d\n", 1.0 / 16.0 + 1.0 / 32.0 == 0.09375);
  return 0;
}
