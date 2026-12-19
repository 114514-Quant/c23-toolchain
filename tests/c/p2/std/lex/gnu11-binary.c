// FEATURES: lang.std.gnu-ext-pre23 lang.lex.int-bin
// ORACLE: any
// gnu11: binary constants are a GNU extension, accepted without -pedantic
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", 0b0, 0b1, 0b1010, 0B11111111);
  printf("%d %d\n", 0b100000000, 0b10101010);
  return 0;
}
