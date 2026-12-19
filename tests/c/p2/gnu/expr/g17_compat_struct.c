// g17: __builtin_types_compatible_p: typedefs are compatible with their underlying types
// FEATURES: lang.gnu.builtins
#include <stdio.h>
typedef int myint;
typedef myint myint2;
typedef double mydbl;
typedef int *intptr;
int main(void) {
  printf("%d %d\n", __builtin_types_compatible_p(myint, int),
         __builtin_types_compatible_p(myint2, myint));
  printf("%d %d\n", __builtin_types_compatible_p(mydbl, double),
         __builtin_types_compatible_p(intptr, int *));
  printf("%d\n", __builtin_types_compatible_p(myint, double));
  return 0;
}
