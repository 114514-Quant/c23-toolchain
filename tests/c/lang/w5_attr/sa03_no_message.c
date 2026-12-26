// FEATURES: lang.decl.static-assert-nomsg
// C23 6.7.12: the string-literal message is optional (new in C23).
// ORACLE: any
#include <stdio.h>
_Static_assert(1);
_Static_assert(1 + 1 == 2);
int main(void) {
  printf("no-message form accepted\n");
  return 0;
}
