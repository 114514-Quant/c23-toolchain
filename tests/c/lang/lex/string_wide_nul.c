// FEATURES: lang.lex.string-prefix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", L"ab"[2], u"ab"[2], U"ab"[2]);
  printf("%d %d %d\n", (int)sizeof(L"a"), (int)sizeof(u"a"), (int)sizeof(U"a"));
  printf("%d %d\n", u8"a"[1], U"a"[1]);
  return 0;
}
