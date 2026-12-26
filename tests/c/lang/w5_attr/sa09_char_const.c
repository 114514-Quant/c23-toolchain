// FEATURES: lang.decl.static-assert-nomsg
// C23 6.7.12: character constants in the controlling expression.
// ORACLE: any
#include <stdio.h>
_Static_assert('A' == 65);
_Static_assert('\n' == 10);
_Static_assert('a' < 'b');
int main(void) {
  printf("%d\n", 'z' - 'a');
  return 0;
}
