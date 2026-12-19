// FEATURES: lang.lex.int-bin
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", 0b1010);
  printf("%d\n", 0B11111111);
  printf("%d\n", 0b1'0'1);
  printf("%d\n", 0b11111111 == 0xFF);
  return 0;
}
