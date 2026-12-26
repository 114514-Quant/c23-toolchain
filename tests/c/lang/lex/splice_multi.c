// FEATURES: lang.lex.line-splice
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 1\
\
2;                         /* two consecutive splices: 12 */
  int ab\
cd\
ef = 5;                    /* identifier spliced across 3 lines */
  printf("%d %d\n", a, abcdef);
  const char *s = "x" \
                  "y";     /* splice between string tokens */
  printf("%d\n", s[0] + s[1]);
  return 0;
}
