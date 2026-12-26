/* g26: __builtin_types_compatible_p with pointer and array element types */
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d %d\n", __builtin_types_compatible_p(double *, double *),
         __builtin_types_compatible_p(int, long));
  return 0;
}
