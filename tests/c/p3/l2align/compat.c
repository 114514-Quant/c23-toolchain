// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// A typedef with `aligned(N)` is still type-compatible with the plain type:
// pointers interchange, arguments pass, and `_Generic` selects the same arm.
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));

ai8 g = 42;

int takeint(int v) { return v + 1; }

int main(void) {
  ai8 x = 7;
  int *p = &x;            /* ai8* and int* are compatible */
  *p = 10;
  printf("%d\n", x);
  int *q = &g;
  printf("%d\n", *q);
  printf("%d\n", takeint(x));
  printf("%d\n", _Generic(x, int: 1, default: 2));
  printf("%d\n", __builtin_types_compatible_p(ai8, int));
  return 0;
}
