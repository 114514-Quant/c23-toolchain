// FEATURES: lang.lex.line-splice
// ORACLE: host
#include <stdio.h>
int ma\
in(void) {
  in\
t x = 1 + \
2;
  const char *s = "ab\
cd";
  /* comment \
   continues */
  printf("%d\n", x);
  printf("%d\n", (int)sizeof("abcd") - 5);
  printf("%s\n", s);
  return 0;
}
