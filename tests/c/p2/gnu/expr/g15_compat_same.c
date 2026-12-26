// g15: __builtin_types_compatible_p: identical types are compatible
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", __builtin_types_compatible_p(int, int),
         __builtin_types_compatible_p(long, long),
         __builtin_types_compatible_p(double, double));
  printf("%d %d\n", __builtin_types_compatible_p(int *, int *),
         __builtin_types_compatible_p(char *, char *));
  return 0;
}
