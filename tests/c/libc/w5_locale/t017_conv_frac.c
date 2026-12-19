// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <limits.h>

/* C23 7.11.2.1: in the "C" locale int_frac_digits and frac_digits are
   CHAR_MAX (no monetary formatting is available). */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (lc->int_frac_digits != CHAR_MAX) return 2;
  if (lc->frac_digits != CHAR_MAX) return 3;
  return 0;
}
