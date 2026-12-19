// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: after a failed selection, "C" can still be selected
   and is reported back. */
int main(void) {
  if (setlocale(LC_ALL, "zz_NO_SUCH_LOCALE_zz") != 0) return 1;
  {
    const char *r = setlocale(LC_ALL, "C");
    if (r == 0) return 2;
    if (strcmp(r, "C") != 0) return 3;
  }
  return 0;
}
