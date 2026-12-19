// FEATURES: lang.lex.char-escapes lang.lex.string-lit
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  printf("%d %d\n", strcmp("\x41\x42", "AB"), strcmp("\101\102", "AB"));
  printf("%d %d\n", "a\tb"[1], "\\"[0]);
  printf("%d %d\n", "\""[0], "\?"[0]);
  printf("%d %d\n", (int)strlen("\x41\x42"), (int)sizeof("\x41\x42"));
  return 0;
}
