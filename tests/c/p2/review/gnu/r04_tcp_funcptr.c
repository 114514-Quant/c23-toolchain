// r04: __builtin_types_compatible_p on function-pointer types (regression guard: scalar
// function-pointer types lower fine).  GCC: identical function pointer types are compatible;
// different parameter or return types make them incompatible.
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(int (*)(int), int (*)(int)));   /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int (*)(int), int (*)(long)));  /* 0 */
  printf("%d\n", __builtin_types_compatible_p(int (*)(void), void (*)(void)));/* 0 */
  printf("%d\n", __builtin_types_compatible_p(void *, void *));               /* 1 */
  return 0;
}
