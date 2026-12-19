// FEATURES: lang.lex.char-prefix lang.lex.char-escapes
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", u'\u00e9', U'\u00e9', L'\u00e9');
  printf("%d %d\n", U'\U0001F600', u'\u4e2d');
  printf("%d %d\n", L'\0', u'\0');
  return 0;
}
