// FEATURES: libc.locale.setlocale libc.locale.LC_COLLATE libc.locale.LC_CTYPE libc.locale.LC_MONETARY libc.locale.LC_NUMERIC libc.locale.LC_TIME
// EXIT: 0
// MODE: run
#include <locale.h>

/* C23 7.11.1.1: "" is accepted for every individual category (which
   locale it names is environment-dependent, so only non-NULL is
   asserted). */
int cats[5] = { LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME };

int main(void) {
  int i;
  for (i = 0; i < 5; i++) {
    if (setlocale(cats[i], "") == 0) return 1;
  }
  return 0;
}
