// FEATURES: lang.lex.string-concat lang.lex.string-prefix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", (int)sizeof(u8"a" "b"), u8"a" "b"[0], u8"a" "b"[1]);
  printf("%d %d\n", (int)sizeof(L"a" "b"), L"a" "b"[1]);
  printf("%d %d\n", (int)sizeof("x" u8"y"), "x" u8"y"[1]);
  return 0;
}
