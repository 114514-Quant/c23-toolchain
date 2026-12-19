// FEATURES: lang.decl.static-assert
// C23 6.7.12: static assertion at file scope; a nonzero constant-expression is satisfied.
// ORACLE: any
#include <stdio.h>
_Static_assert(2 + 2 == 4, "math must work");
_Static_assert(sizeof(int) == 4, "int is 32 bits here");
int main(void) {
  printf("ok\n");
  return 0;
}
