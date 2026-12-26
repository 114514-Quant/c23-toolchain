// FEATURES: lang.lex.string-concat
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  printf("%d %d\n", strcmp("ab" "cd", "abcd"), (int)sizeof("ab" "cd"));
  printf("%d %d\n", strcmp("\x41" "BC", "ABC"), strcmp("a" "b" "c" "d", "abcd"));
  printf("%d %d\n", (int)sizeof("" ""), strcmp("", ""));
  return 0;
}
