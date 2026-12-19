// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: a failed selection returns NULL and leaves the current
   locale in effect; a NULL query still reports "C". */
int main(void) {
  if (setlocale(LC_ALL, "zz_NO_SUCH_LOCALE_zz") != 0) return 1;
  {
    const char *q = setlocale(LC_ALL, 0);
    if (q == 0) return 2;
    if (strcmp(q, "C") != 0) return 3;
  }
  return 0;
}
