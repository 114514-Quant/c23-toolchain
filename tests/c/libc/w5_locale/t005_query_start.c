// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// MODE: run
// EXIT: 0
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: at program entry the C locale is in effect;
   setlocale(cat, 0) queries it without changing anything. */
int main(void) {
  const char *r = setlocale(LC_ALL, 0);
  if (r == 0) return 1;
  if (strcmp(r, "C") != 0) return 2;
  return 0;
}
