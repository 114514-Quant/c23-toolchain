// FEATURES: lang.std.c23-mode lang.lex.char-prefix
// ORACLE: any
// C23: u8 character constants are standard
#include <stdio.h>
int main(void) {
  printf("%d %d\n", u8'a', (int)sizeof(u8'a'));
  return 0;
}
