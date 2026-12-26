// FEATURES: lang.lex.char-escapes lang.type.char-signed
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", '\0', '\7', '\60', '\101');
  printf("%d %d\n", '\377', '\x41');
  printf("%d %d %d\n", '\x0', '\x7f', '\xff');
  return 0;
}
