// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: repeated localeconv() calls in an unchanged locale
   report the same values. */
int main(void) {
  struct lconv *a = localeconv();
  struct lconv *b = localeconv();
  if (a == 0 || b == 0) return 1;
  if (strcmp(a->decimal_point, b->decimal_point) != 0) return 2;
  if (strcmp(a->grouping, b->grouping) != 0) return 3;
  if (a->frac_digits != b->frac_digits) return 4;
  if (a->p_sign_posn != b->p_sign_posn) return 5;
  return 0;
}
