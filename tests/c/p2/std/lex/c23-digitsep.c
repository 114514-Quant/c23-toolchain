// FEATURES: lang.std.c23-mode lang.lex.digit-sep
// ORACLE: any
// C23: digit separators in decimal, hex, octal and binary integer constants
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 1'000'000, 1'2'3'4, 1'0);
  printf("%d %d %d\n", 0x1'F, 0b1'0'1, 01'2);
  printf("%u\n", 4'294'967'295u);
  return 0;
}
