// FEATURES: lang.decl.static-assert
// MODE: run
// ORACLE: any
#include <stdio.h>
enum E { E1 = 10, E2 };
_Static_assert(E1 + E2 == 21, "enum arithmetic");
_Static_assert(sizeof(struct { char c; int i; }) == 8, "struct padding");
_Static_assert(_Generic(1, int: 1, default: 0), "generic int");
_Static_assert((1 << 10) == 1024, "shift");
_Static_assert(sizeof(char[13]) == 13, "array size");
int main(void) {
  printf("%d\n", E2);
  return 0;
}
