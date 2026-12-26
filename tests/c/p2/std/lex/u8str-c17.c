// FEATURES: lang.std.c17-mode lang.lex.char-prefix
// CFLAGS: -std=c17
// C17 behaves like C11: u8"…" is an ordinary UTF-8 string literal.
#include <stdio.h>
int main(void) {
  const char *p = (const char *)u8"ab";
  printf("%s\n", u8"ab");
  printf("%d\n", (int)(sizeof(u8"ab") - 1));
  printf("%d %d\n", p[0], p[1]);
  return 0;
}
