// FEATURES: lang.decl.static-assert
// C23 6.7.12: conditional expressions are allowed in the controlling constant.
// ORACLE: any
#include <stdio.h>
_Static_assert(1 ? 2 : 3, "ternary true arm");
_Static_assert(0 ? 1 : 2 == 2, "ternary false arm");
int main(void) {
  printf("%d\n", 0 ? 1 : 2);
  return 0;
}
