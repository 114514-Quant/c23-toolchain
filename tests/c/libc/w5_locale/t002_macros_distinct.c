// FEATURES: libc.locale.LC_ALL libc.locale.LC_COLLATE libc.locale.LC_CTYPE libc.locale.LC_MONETARY libc.locale.LC_NUMERIC libc.locale.LC_TIME
// MODE: run
// EXIT: 0
#include <locale.h>

/* C23 7.11: the LC_* category macros shall have distinct values.
   (The concrete values are implementation-defined; only distinctness is checked.) */
int main(void) {
  if (LC_CTYPE == LC_COLLATE) return 1;
  if (LC_CTYPE == LC_MONETARY) return 2;
  if (LC_CTYPE == LC_NUMERIC) return 3;
  if (LC_CTYPE == LC_TIME) return 4;
  if (LC_CTYPE == LC_ALL) return 5;
  if (LC_COLLATE == LC_MONETARY) return 6;
  if (LC_COLLATE == LC_NUMERIC) return 7;
  if (LC_COLLATE == LC_TIME) return 8;
  if (LC_COLLATE == LC_ALL) return 9;
  if (LC_MONETARY == LC_NUMERIC) return 10;
  if (LC_MONETARY == LC_TIME) return 11;
  if (LC_MONETARY == LC_ALL) return 12;
  if (LC_NUMERIC == LC_TIME) return 13;
  if (LC_NUMERIC == LC_ALL) return 14;
  if (LC_TIME == LC_ALL) return 15;
  return 0;
}
