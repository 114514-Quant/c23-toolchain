// FEATURES: lang.decl.static-assert
// C23 6.7.12: <limits.h> macros and unsigned wraparound in a static assertion.
// ORACLE: any
#include <limits.h>
#include <stdio.h>
_Static_assert(CHAR_BIT == 8, "byte width");
_Static_assert(0u - 1u == UINT_MAX, "unsigned wraparound");
_Static_assert(INT_MAX > 0, "int max positive");
int main(void) {
  printf("%d %d\n", CHAR_BIT, INT_MAX > 0);
  return 0;
}
