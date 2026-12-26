// FEATURES: libc.locale.setlocale libc.locale.LC_ALL libc.locale.LC_CTYPE
// MODE: run
// EXIT: 0
// ORACLE: gcc
// POSIX 7.1.1 / C23 7.11.1.1: "POSIX" is not a locale name here, but the
// name "POSIX" must be accepted as an alias of "C" (POSIX requires it;
// glibc also answers "C" for it).  The selected locale is our only one,
// so the return value and every later query report "C".
#include <locale.h>
#include <string.h>

int main(void) {
  const char *r = setlocale(LC_ALL, "POSIX");
  if (r == 0) return 1;
  if (strcmp(r, "C") != 0) return 2;
  /* the selection is visible through later queries, every category */
  const char *q = setlocale(LC_ALL, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 3;
  q = setlocale(LC_CTYPE, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 4;
  q = setlocale(LC_TIME, 0);
  if (q == 0 || strcmp(q, "C") != 0) return 5;
  return 0;
}
