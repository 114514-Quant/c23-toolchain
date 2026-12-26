// FEATURES: lang.decl.static-assert-nomsg
// MODE: run
// ORACLE: any
#include <stdio.h>
_Static_assert(2 + 2 == 4);
int main(void) {
  _Static_assert(sizeof(char) == 1);
  printf("ok\n");
  return 0;
}
