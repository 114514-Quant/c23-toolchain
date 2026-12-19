// FEATURES: libc.locale.localeconv
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.2.1: in the "C" locale decimal_point is ".". */
int main(void) {
  struct lconv *lc = localeconv();
  if (lc == 0) return 1;
  if (strcmp(lc->decimal_point, ".") != 0) return 2;
  return 0;
}
