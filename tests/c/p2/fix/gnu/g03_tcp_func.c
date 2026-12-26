// g03: __builtin_types_compatible_p on function types.  Two function types are
// compatible when their return types and parameter types are compatible; a typedef
// names the same function type.  c23cc's old _Generic lowering could not build a
// compound literal of function type and rejected these operands.
// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
typedef int fn_t(int);
typedef int fn2_t(long);
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(fn_t, fn_t));        /* 1 */
  printf("%d\n", __builtin_types_compatible_p(fn_t, fn2_t));       /* 0 */
  typedef void vfn_t(void);
  printf("%d\n", __builtin_types_compatible_p(vfn_t, vfn_t));     /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int (*)(int), int (*)(int))); /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int (*)(int), fn_t *));       /* 1 */
  return 0;
}
