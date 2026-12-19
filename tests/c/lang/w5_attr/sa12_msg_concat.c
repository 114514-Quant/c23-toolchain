// FEATURES: lang.decl.static-assert
// C23 6.7.12: the message may be a concatenation of string literals.
// ORACLE: any
#include <stdio.h>
_Static_assert(1, "concat" "enated");
int main(void) {
  printf("concat ok\n");
  return 0;
}
