// FEATURES: lang.lex.string-concat
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(u8"a" "b"));
  printf("%d\n", (int)sizeof("a" u8"b"));
  printf("%d\n", (u8"a" "b")[1]);
  printf("%d\n", (int)sizeof(L"a" L"b"));
  printf("%d\n", (int)sizeof(u8"ab" "cd"));
  return 0;
}
