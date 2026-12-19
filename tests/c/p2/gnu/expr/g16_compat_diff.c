// g16: __builtin_types_compatible_p: distinct types are not compatible
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", __builtin_types_compatible_p(int, long),
         __builtin_types_compatible_p(int, char),
         __builtin_types_compatible_p(float, double));
  printf("%d %d\n", __builtin_types_compatible_p(int *, char *),
         __builtin_types_compatible_p(int, int *));
  return 0;
}
