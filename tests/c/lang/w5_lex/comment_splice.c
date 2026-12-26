// FEATURES: lang.lex.comments lang.lex.line-splice
// ORACLE: host
#include <stdio.h>
int main(void) {
  int x = 1;
  // this comment continues \
x = 2;
  printf("%d\n", x);
  return 0;
}
