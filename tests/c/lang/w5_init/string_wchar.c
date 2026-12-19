// FEATURES: lang.init.string-array lang.lex.string-prefix
// ORACLE: any
#include <stdio.h>
#include <stddef.h>
int main(void) {
  wchar_t w[] = L"ab";
  printf("%d %d %d\n", (int)(sizeof w / sizeof w[0]), (int)w[0], w[2] == 0);
  return 0;
}
