// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <limits.h>

/* C23 7.11.2.1: in the "C" locale p_sign_posn and n_sign_posn are
   CHAR_MAX. */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (lc->p_sign_posn != CHAR_MAX) return 2;
  if (lc->n_sign_posn != CHAR_MAX) return 3;
  return 0;
}
