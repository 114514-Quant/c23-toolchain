// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: the "C" locale decimal point is exactly the one
   character '.'. */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (strlen(lc->decimal_point) != 1) return 2;
  if (lc->decimal_point[0] != '.') return 3;
  return 0;
}
