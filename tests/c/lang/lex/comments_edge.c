// FEATURES: lang.lex.comments
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* comment with // inside */
  int a = 1;
  // comment with /* inside
  int b = 2;
  /* multi
     line
     comment */
  int c = 3;
  printf("%d %d %d\n", a, b, c);
  printf("%d\n", 10 /* inline */ + 5);
  return 0;
}
