// FEATURES: lang.lex.line-splice
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  const char *s = "ab\
cd";                       /* spliced inside a string literal */
  printf("%d %d\n", (int)strlen(s), strcmp(s, "abcd"));
  printf("%d %d\n", s[0], s[2]);
  return 0;
}
