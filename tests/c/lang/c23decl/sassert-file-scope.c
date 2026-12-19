// FEATURES: lang.decl.static-assert
// MODE: run
// ORACLE: any
#include <stdio.h>
_Static_assert(1 + 1 == 2, "two");
_Static_assert(sizeof(int) == 4, "int is 4 bytes");
_Static_assert(sizeof(long) == 8, "long is 8 bytes");
_Static_assert('A' == 65, "ascii A");
_Static_assert(-1 < 0, "signed comparison");
int main(void) {
  printf("ok\n");
  return 0;
}
