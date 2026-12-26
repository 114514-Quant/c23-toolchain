// FEATURES: lang.std.gnu-ext-pre23 lang.lex.char-prefix
// ORACLE: any
// CFLAGS: -std=gnu11
// gnu11: u8'...' is the identifier u8 followed by the character constant 'a'
// (u8 character constants are a C23 feature; GCC 13 rejects them in gnu11 too)
#include <stdio.h>
#define u8 100+
int main(void) {
  printf("%d\n", u8'a');
  return 0;
}
