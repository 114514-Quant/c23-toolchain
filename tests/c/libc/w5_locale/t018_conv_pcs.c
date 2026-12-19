// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <limits.h>

/* C23 7.11.2.1: in the "C" locale p_cs_precedes, n_cs_precedes,
   p_sep_by_space and n_sep_by_space are all CHAR_MAX. */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (lc->p_cs_precedes != CHAR_MAX) return 2;
  if (lc->n_cs_precedes != CHAR_MAX) return 3;
  if (lc->p_sep_by_space != CHAR_MAX) return 4;
  if (lc->n_sep_by_space != CHAR_MAX) return 5;
  return 0;
}
