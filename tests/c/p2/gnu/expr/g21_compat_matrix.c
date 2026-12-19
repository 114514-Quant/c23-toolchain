// g21: __builtin_types_compatible_p matrix over the basic types
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d", __builtin_types_compatible_p(int, int));
  printf(" %d", __builtin_types_compatible_p(int, unsigned));
  printf(" %d", __builtin_types_compatible_p(char, signed char));
  printf(" %d", __builtin_types_compatible_p(float, float));
  printf(" %d\n", __builtin_types_compatible_p(long, int));
  return 0;
}
