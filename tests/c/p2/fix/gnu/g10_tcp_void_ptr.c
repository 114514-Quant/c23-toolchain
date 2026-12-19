// g10: __builtin_types_compatible_p on void, void * and scalar types.  void is
// compatible only with void; void * is a distinct pointer type from char *.
// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(void, void));        /* 1 */
  printf("%d\n", __builtin_types_compatible_p(void *, void *));    /* 1 */
  printf("%d\n", __builtin_types_compatible_p(void *, char *));    /* 0 */
  printf("%d\n", __builtin_types_compatible_p(long, int));         /* 0 */
  printf("%d\n", __builtin_types_compatible_p(unsigned, unsigned));/* 1 */
  printf("%d\n", __builtin_types_compatible_p(double, double));    /* 1 */
  return 0;
}
