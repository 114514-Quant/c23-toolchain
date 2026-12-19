// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: in the "C" locale the monetary separators and grouping
   are all "". */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (strcmp(lc->mon_decimal_point, "") != 0) return 2;
  if (strcmp(lc->mon_thousands_sep, "") != 0) return 3;
  if (strcmp(lc->mon_grouping, "") != 0) return 4;
  return 0;
}
