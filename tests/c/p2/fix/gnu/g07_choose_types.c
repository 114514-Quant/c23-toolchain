// g07: the result type of __builtin_choose_expr is the selected branch's type: the
// branches are not unified, so mismatched branch types are fine and sizeof reflects
// the selected branch.  Nested calls select from the innermost condition first.
// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%zu\n", sizeof(__builtin_choose_expr(1, 1, 1L)));  /* 4 */
  printf("%zu\n", sizeof(__builtin_choose_expr(0, 1, 1L)));  /* 8 */
  printf("%d\n", __builtin_choose_expr(1, 65, 2.5));         /* 65 */
  printf("%d\n", __builtin_choose_expr(1, __builtin_choose_expr(0, 1, 2), 3)); /* 2 */
  printf("%s\n", __builtin_choose_expr(0, 1, "ok"));         /* ok */
  return 0;
}
