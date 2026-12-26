// FEATURES: lang.std.c23-mode lang.lex.int-bin
// ORACLE: any
// C23: binary constants are standard
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 0b0, 0b11111111, 0B1010);
  printf("%d\n", 0b100000000);
  return 0;
}
