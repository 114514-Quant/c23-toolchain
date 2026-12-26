// g04: __builtin_types_compatible_p on arrays and deeper pointer levels.  Top-level
// qualifiers are ignored (const int vs const volatile int is compatible), while
// qualifiers on pointer targets are not (int * vs const int *); signed char, plain
// char and unsigned char are three distinct types.
// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(int[3], int[3]));         /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int[3], int[4]));         /* 0 */
  printf("%d\n", __builtin_types_compatible_p(char[5], char[5]));       /* 1 */
  printf("%d\n", __builtin_types_compatible_p(const int, const volatile int)); /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int *, int *));           /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int *, const int *));     /* 0 */
  printf("%d\n", __builtin_types_compatible_p(int **, int **));         /* 1 */
  printf("%d\n", __builtin_types_compatible_p(signed char, char));      /* 0 */
  printf("%d\n", __builtin_types_compatible_p(unsigned char, char));    /* 0 */
  printf("%d\n", __builtin_types_compatible_p(float, double));          /* 0 */
  return 0;
}
