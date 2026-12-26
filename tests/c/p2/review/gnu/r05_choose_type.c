// r05: __builtin_choose_expr keeps the two branches' types separate: only the selected
// branch contributes to the result type, so mismatched branch types are fine.  c23cc lowers
// the builtin to a conditional expression, which unifies the branch types and rejects the
// file ("type mismatch in conditional expression").
// GCC semantics: the builtin has type int for (1, 1, "x"); sizeof of the (1, 1, 1L) form is 4.
// FEATURES: lang.gnu.builtins lang.expr.conditional
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_choose_expr(1, 1, "x"));   /* 1 */
  printf("%s\n", __builtin_choose_expr(0, 1, "x"));   /* x */
  printf("%zu\n", sizeof(__builtin_choose_expr(1, 1, 1L)));  /* 4 */
  return 0;
}
