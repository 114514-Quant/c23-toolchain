// FEATURES: libc.locale.setlocale libc.locale.LC_COLLATE libc.locale.LC_CTYPE libc.locale.LC_MONETARY libc.locale.LC_NUMERIC libc.locale.LC_TIME
// MODE: run
// EXIT: 0
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: after setlocale(LC_ALL, "C"), a NULL query on every
   category reports "C". */
int cats[5] = { LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME };

int main(void) {
  int i;
  if (setlocale(LC_ALL, "C") == 0) return 1;
  for (i = 0; i < 5; i++) {
    const char *r = setlocale(cats[i], 0);
    if (r == 0) return 2;
    if (strcmp(r, "C") != 0) return 3;
  }
  return 0;
}
