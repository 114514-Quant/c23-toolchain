// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// MODE: run
// EXIT: 0
// ORACLE: gcc
// C23 7.11.1.1: a locale name that cannot be selected makes setlocale
// return a null pointer and leave the current locale unchanged.  Only the
// aliases "POSIX", "C.UTF-8" and "C.utf8" were added; every other name
// must still fail without disturbing the setting.  Only names that cannot
// exist on any machine are used (a real locale such as "en_US.UTF-8" is
// accepted by glibc wherever it is installed).
#include <locale.h>
#include <string.h>

int main(void) {
  if (setlocale(LC_ALL, "POSIX") == 0) return 1; /* establish a known state */
  const char *before = setlocale(LC_ALL, 0);
  if (before == 0 || strcmp(before, "C") != 0) return 2;
  if (setlocale(LC_ALL, "xx_INVALID.UTF-8") != 0) return 3;
  if (setlocale(LC_CTYPE, "zz_ZZ") != 0) return 4;
  if (setlocale(LC_NUMERIC, "C.UTF-16") != 0) return 5;
  if (setlocale(LC_TIME, "POSIXX") != 0) return 6;
  const char *after = setlocale(LC_ALL, 0);
  if (after == 0 || strcmp(after, "C") != 0) return 7;
  /* the failed calls did not disturb per-category queries either */
  if (strcmp(setlocale(LC_MONETARY, 0), "C") != 0) return 8;
  return 0;
}
