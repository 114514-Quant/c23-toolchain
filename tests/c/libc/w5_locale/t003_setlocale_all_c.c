// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// MODE: run
// EXIT: 0
#include <locale.h>
#include <string.h>

/* C23 7.11.1.1: setlocale(LC_ALL, "C") selects the minimal environment;
   it returns the string associated with the new locale. */
int main(void) {
  const char *r = setlocale(LC_ALL, "C");
  if (r == 0) return 1;
  if (strcmp(r, "C") != 0) return 2;
  return 0;
}
