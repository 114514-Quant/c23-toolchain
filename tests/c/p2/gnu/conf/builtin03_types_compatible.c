// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(int, int));
  printf("%d\n", __builtin_types_compatible_p(int, long));
  printf("%d\n", __builtin_types_compatible_p(int, unsigned int));
  printf("%d\n", __builtin_types_compatible_p(char *, char *));
  printf("%d\n", __builtin_types_compatible_p(char *, const char *));
  printf("%d\n", __builtin_types_compatible_p(int[5], int[5]));
  printf("%d\n", __builtin_types_compatible_p(int[5], int[6]));
  printf("%d\n", __builtin_types_compatible_p(double, double));
  return 0;
}
