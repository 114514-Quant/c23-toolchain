// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: in the "C" locale int_curr_symbol and currency_symbol
   are both "". */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (strcmp(lc->int_curr_symbol, "") != 0) return 2;
  if (strcmp(lc->currency_symbol, "") != 0) return 3;
  return 0;
}
