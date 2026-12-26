// FEATURES: lang.lex.string-lit
// ORACLE: host
#include <stdio.h>
#include <string.h>
int main(void) {
  printf("%d\n", (int)sizeof("hello"));
  printf("%d\n", (int)sizeof(""));
  printf("%d\n", (int)sizeof("a"));
  printf("%d\n", "abc"[1]);
  printf("%d\n", (int)sizeof("\0"));
  printf("%d\n", (int)sizeof("a\0b"));
  printf("%d\n", (int)strlen("hello"));
  printf("%d\n", (int)strlen(""));
  return 0;
}
