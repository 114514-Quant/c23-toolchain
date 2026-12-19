// FEATURES: lang.std.gnu-ext-pre23 lang.lex.int-bin
// ORACLE: any
// gnu11: binary constants in expressions, switch cases and shifts
#include <stdio.h>
int main(void) {
  int x = 0b1100 & 0b1010;
  switch (0b101) { case 0b101: printf("case %d\n", x); break; }
  printf("%d %d\n", 0b1 << 4, 0b111 >> 1);
  return 0;
}
