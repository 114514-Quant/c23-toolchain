// FEATURES: lang.lex.string-prefix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", u8"ab"[0], u"ab"[0], U"ab"[0], L"ab"[0]);
  printf("%d %d\n", u"\u00e9"[0], U"\U0001F600"[0]);
  printf("%d %d\n", L"\u00e9"[0], u8"\n"[0]);
  return 0;
}
