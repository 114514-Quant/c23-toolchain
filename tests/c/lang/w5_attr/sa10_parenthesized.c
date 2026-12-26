// FEATURES: lang.decl.static-assert
// C23 6.7.12: the constant-expression may be parenthesized.
// ORACLE: any
#include <stdio.h>
_Static_assert(((1)), "parens");
int main(void) {
  _Static_assert((((2)) == 2), "more parens");
  printf("parenthesized ok\n");
  return 0;
}
