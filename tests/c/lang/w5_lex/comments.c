// FEATURES: lang.lex.comments
// ORACLE: host
#include <stdio.h>
/* block comment
   spanning lines */
int main(void) {
  /* comment with // inside */
  int a = 1; // line comment
  int/**/b = 2; /* comment is one space */
  int c = 10 /* inline */ + 5;
  /* /* comments do not nest */ int d = 3;
  printf("%d\n", a);
  printf("%d\n", b);
  printf("%d\n", c);
  printf("%d\n", d);
  return 0;
}
