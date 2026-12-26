// FEATURES: lang.lex.char-escapes lang.lex.char-prefix
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", u'\u00e9');
  printf("%d\n", U'\u00e9');
  printf("%d\n", L'\u00e9');
  printf("%d\n", (int)U'\U0001F600');
  printf("%d\n", (int)u'\u4e2d');
  return 0;
}
