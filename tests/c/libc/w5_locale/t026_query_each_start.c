// FEATURES: libc.locale.setlocale libc.locale.LC_COLLATE libc.locale.LC_CTYPE libc.locale.LC_MONETARY libc.locale.LC_NUMERIC libc.locale.LC_TIME
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: at program entry every category's current locale is
   "C" (the C locale is in effect at startup). */
int cats[5] = { LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME };

int main(void) {
  int i;
  for (i = 0; i < 5; i++) {
    const char *r = setlocale(cats[i], 0);
    if (r == 0) return 1;
    if (strcmp(r, "C") != 0) return 2;
  }
  return 0;
}
