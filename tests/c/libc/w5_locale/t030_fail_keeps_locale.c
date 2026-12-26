// FEATURES: libc.locale.setlocale libc.locale.LC_NUMERIC
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: a failed selection leaves the specified category's
   current locale unchanged. */
int main(void) {
  const char *q;
  if (setlocale(LC_NUMERIC, "C") == 0) return 1;
  if (setlocale(LC_NUMERIC, "zz_NO_SUCH_LOCALE_zz") != 0) return 2;
  q = setlocale(LC_NUMERIC, 0);
  if (q == 0) return 3;
  if (strcmp(q, "C") != 0) return 4;
  return 0;
}
