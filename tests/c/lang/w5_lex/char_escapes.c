// FEATURES: lang.lex.char-escapes
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", '\n');
  printf("%d\n", '\t');
  printf("%d\n", '\v');
  printf("%d\n", '\b');
  printf("%d\n", '\r');
  printf("%d\n", '\f');
  printf("%d\n", '\a');
  printf("%d\n", '\0');
  printf("%d\n", '\7');
  printf("%d\n", '\77');
  printf("%d\n", '\101');
  printf("%d\n", '\x41');
  printf("%d\n", '\x7F');
  printf("%d\n", '\x8');
  return 0;
}
