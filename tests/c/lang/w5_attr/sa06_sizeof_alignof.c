// FEATURES: lang.decl.static-assert
// C23 6.7.12: sizeof and _Alignof expressions in the controlling constant.
// ORACLE: any
#include <stdio.h>
_Static_assert(sizeof(char) == 1, "char is one byte");
_Static_assert(_Alignof(char) == 1, "char alignment");
_Static_assert(sizeof(int) <= sizeof(long), "int fits in long");
_Static_assert(_Alignof(long) >= _Alignof(int), "alignment order");
int main(void) {
  printf("sizes ok\n");
  return 0;
}
