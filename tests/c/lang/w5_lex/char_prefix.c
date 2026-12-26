// FEATURES: lang.lex.char-prefix
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", u8'a');
  printf("%d\n", u'a');
  printf("%d\n", U'a');
  printf("%d\n", L'a');
  printf("%d\n", (int)sizeof(u8'a'));
  printf("%d\n", (int)sizeof(u'a'));
  printf("%d\n", (int)sizeof(U'a'));
  printf("%d\n", (int)sizeof(L'a'));
  return 0;
}
