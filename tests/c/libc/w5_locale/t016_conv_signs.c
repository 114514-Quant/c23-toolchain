// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: in the "C" locale positive_sign is "" and
   negative_sign is "". */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (strcmp(lc->positive_sign, "") != 0) return 2;
  if (strcmp(lc->negative_sign, "") != 0) return 3;
  return 0;
}
