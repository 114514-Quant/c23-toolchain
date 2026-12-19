// g01: __builtin_types_compatible_p folds to an integer constant, so it is usable
// in _Static_assert, array sizes and case labels (GCC folds it at compile time).
// c23cc's old _Generic lowering was also constant-foldable, but rejected aggregate
// and void type operands outright; the direct comparison keeps the ICE property.
// FEATURES: lang.gnu.builtins lang.expr.const-expr lang.decl.static-assert
// MODE: run
#include <stdio.h>
_Static_assert(__builtin_types_compatible_p(int, int), "tcp ice");
_Static_assert(!__builtin_types_compatible_p(int, long), "tcp ice 2");
int buf[__builtin_types_compatible_p(char[4], char[4])];
int main(void) {
  switch (1) {
  case __builtin_types_compatible_p(int, const int):
    printf("case ok\n");
    break;
  }
  printf("%zu\n", sizeof buf / sizeof buf[0]);
  return 0;
}
