// FEATURES: lang.lex.char-const
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 'ab', 'abc', 'a');
  printf("%d %d\n", (int)sizeof('ab'), 'A1');
  return 0;
}
