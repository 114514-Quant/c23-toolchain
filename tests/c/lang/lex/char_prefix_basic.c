// FEATURES: lang.lex.char-prefix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", u8'a', u'a', U'a', L'a');
  printf("%d %d %d %d\n", (int)sizeof(u8'a'), (int)sizeof(u'a'), (int)sizeof(U'a'), (int)sizeof(L'a'));
  printf("%d %d\n", u8'\n', L'\t');
  return 0;
}
