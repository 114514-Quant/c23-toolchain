// FEATURES: lang.lex.string-lit
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  const char *s = "a\0b";
  printf("%d %d %d\n", (int)sizeof("a\0b"), (int)strlen(s), s[1]);
  printf("%d %d\n", s[2], memcmp("a\0b", "a\0b", 4));
  const char *t = "a" "\0" "b";
  printf("%d %d\n", (int)sizeof("a" "\0" "b"), memcmp(t, s, 4));
  return 0;
}
