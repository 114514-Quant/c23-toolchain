// r01: __builtin_types_compatible_p ignores top-level type qualifiers (GCC semantics:
// "the unqualified versions of the types"), but qualifiers on the pointed-to type of a
// pointer do matter.  c23cc lowers the builtin to _Generic over a compound literal, where
// the controlling expression undergoes lvalue conversion and the qualified association no
// longer matches: it returns 0 for (int, const int).
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  int r = 0;
  r += __builtin_types_compatible_p(int, const int);        /* 1 */
  r += __builtin_types_compatible_p(int, volatile int);     /* 1 */
  r += __builtin_types_compatible_p(char, const char);      /* 1 */
  r += __builtin_types_compatible_p(char *, const char *);  /* 0 */
  r += __builtin_types_compatible_p(const int *, int *);    /* 0 */
  printf("%d\n", r);                                        /* 2 */
  return 0;
}
