// FEATURES: lang.decl.static-assert lang.decl.static-assert-nomsg
// MODE: run
// ORACLE: gcc
#include <stdio.h>
static_assert(sizeof(int) == 4, "int");
static_assert(1);
int main(void) {
  static_assert(2 + 2 == 4, "math");
  static_assert(3);
  printf("ok\n");
  return 0;
}
