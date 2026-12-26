// FEATURES: libc.locale.localeconv libc.locale.struct_lconv
// EXIT: 0
// MODE: run
#include <locale.h>

/* C23 7.11.2.1: localeconv() returns a pointer to a filled struct; the
   string members are valid (non-null) pointers. */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (lc->decimal_point == 0) return 2;
  if (lc->thousands_sep == 0) return 3;
  if (lc->grouping == 0) return 4;
  if (lc->mon_decimal_point == 0) return 5;
  if (lc->mon_thousands_sep == 0) return 6;
  if (lc->mon_grouping == 0) return 7;
  if (lc->int_curr_symbol == 0) return 8;
  if (lc->currency_symbol == 0) return 9;
  if (lc->positive_sign == 0) return 10;
  if (lc->negative_sign == 0) return 11;
  return 0;
}
