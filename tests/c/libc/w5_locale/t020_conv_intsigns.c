// FEATURES: libc.locale.localeconv libc.locale.struct_lconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <limits.h>

/* C23 7.11.2.1: the six C23 int_* members of struct lconv are all
   CHAR_MAX in the "C" locale. */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (lc->int_p_cs_precedes != CHAR_MAX) return 2;
  if (lc->int_n_cs_precedes != CHAR_MAX) return 3;
  if (lc->int_p_sep_by_space != CHAR_MAX) return 4;
  if (lc->int_n_sep_by_space != CHAR_MAX) return 5;
  if (lc->int_p_sign_posn != CHAR_MAX) return 6;
  if (lc->int_n_sign_posn != CHAR_MAX) return 7;
  return 0;
}
