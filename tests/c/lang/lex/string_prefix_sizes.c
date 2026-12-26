// FEATURES: lang.lex.string-prefix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", (int)sizeof(u8"ab"), (int)sizeof(u"ab"), (int)sizeof(U"ab"));
  printf("%d %d\n", (int)sizeof(L"ab"), (int)sizeof("ab"));
  printf("%d %d %d\n", (int)sizeof(u8""), (int)sizeof(u""), (int)sizeof(U""));
  return 0;
}
