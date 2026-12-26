// FEATURES: lang.lex.string-lit
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  printf("%d %d %d\n", "hello"[1], (int)sizeof("abc"), "abc"[3]);
  printf("%d %d\n", *"x", (int)strlen("hello"));
  printf("%d %d\n", (int)sizeof(""), (int)strlen(""));
  return 0;
}
