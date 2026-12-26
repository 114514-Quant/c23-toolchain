// FEATURES: lang.expr.string-literal-obj lang.lex.string-lit
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%zu\n", sizeof("abc"));
  printf("%zu\n", sizeof(""));
  printf("%c %c\n", "abcdef"[2], *"xyz");
  const char *s = "hello";
  printf("%c %c %d\n", s[0], s[4], s[5]);
  printf("%d\n", "abc"[3]);
  return 0;
}
