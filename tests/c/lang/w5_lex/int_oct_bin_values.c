// FEATURES: lang.lex.int-oct lang.lex.int-hex lang.lex.int-bin
// ORACLE: any
// C23 6.4.4.1: octal, hexadecimal and binary integer constants.
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 0755, 0777, 0);
  printf("%d %d %d\n", 0b1010, 0B11111111, 0b1'0'1);
  printf("%d %d\n", 0x0, 0XABC);
  printf("%d\n", 0b11111111 == 0xFF);
  return 0;
}
