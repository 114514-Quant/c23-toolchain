// FEATURES: lang.lex.char-escapes
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", '\n', '\t', '\r', '\a');
  printf("%d %d %d\n", '\b', '\f', '\v');
  printf("%d %d %d %d\n", '\\', '\'', '\"', '\?');
  return 0;
}
