// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// MODE: run
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: "" selects the locale from the implementation-defined
   native environment, so only non-NULL and query self-consistency are
   asserted (the returned name itself is environment-dependent). */
int main(void) {
  const char *r = setlocale(LC_ALL, "");
  if (r == 0) return 1;
  {
    const char *q = setlocale(LC_ALL, 0);
    if (q == 0) return 2;
    if (strcmp(q, r) != 0) return 3;
  }
  return 0;
}
