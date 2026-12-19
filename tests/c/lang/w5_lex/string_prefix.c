// FEATURES: lang.lex.string-prefix
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(L"ab"));
  printf("%d\n", (int)sizeof(u"ab"));
  printf("%d\n", (int)sizeof(U"ab"));
  printf("%d\n", (int)sizeof(u8"ab"));
  printf("%d\n", u"ab"[0]);
  printf("%d\n", U"ab"[1]);
  printf("%d\n", L"ab"[0]);
  printf("%d\n", (int)u"\u00e9"[0]);
  return 0;
}
