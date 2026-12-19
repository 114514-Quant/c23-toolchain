// FEATURES: lang.lex.int-bin
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", 0b0, 0b1, 0b11111111, 0B1010);
  printf("%d %d %d\n", 0b100000000, 0b10101010, 0b1111);
  return 0;
}
