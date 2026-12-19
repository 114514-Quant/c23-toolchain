// FEATURES: lang.lex.char-const
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", 'a');
  printf("%d\n", '0');
  printf("%d\n", ' ');
  printf("%d\n", '\n');
  printf("%d\n", (int)sizeof('a'));
  printf("%d\n", 'z' - 'a');
  return 0;
}
