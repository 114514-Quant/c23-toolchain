// FEATURES: libc.locale.setlocale libc.locale.LC_ALL libc.locale.LC_NUMERIC libc.locale.LC_TIME
// EXIT: 0
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: categories set individually keep their state; a NULL
   query on each reports "C". */
int main(void) {
  const char *q;
  if (setlocale(LC_NUMERIC, "C") == 0) return 1;
  if (setlocale(LC_TIME, "C") == 0) return 2;
  q = setlocale(LC_NUMERIC, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 3;
  q = setlocale(LC_TIME, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 4;
  q = setlocale(LC_ALL, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 6;
  return 0;
}
