/* g28: __builtin_choose_expr-style compile-time selection with __builtin_types_compatible_p */
// FEATURES: lang.gnu.builtins
#include <stdio.h>
#define TYPENAME(x) __builtin_choose_expr(__builtin_types_compatible_p(typeof(x), int), 1, 0)
int main(void) {
  int i = 0;
  double d = 0;
  printf("%d %d\n", TYPENAME(i), TYPENAME(d));
  return 0;
}
