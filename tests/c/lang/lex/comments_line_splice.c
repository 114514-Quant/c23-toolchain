// FEATURES: lang.lex.comments lang.lex.line-splice
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 1;
  // this comment continues onto the next line \
  x = 99;   /* swallowed by the line-continued comment */
  printf("%d\n", x);
  int y = 2; /* normal comment \
     still the same comment, x stays untouched */
  printf("%d\n", y);
  return 0;
}
