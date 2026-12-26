// FEATURES: lang.lex.line-splice
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 12\
3;                         /* 123 */
  in\
t b = 7;                   /* `int` spliced mid-keyword */
  printf("%d %d\n", a, b);
  int c = 1 + \
2 + 3;
  printf("%d\n", c);
  return 0;
}
