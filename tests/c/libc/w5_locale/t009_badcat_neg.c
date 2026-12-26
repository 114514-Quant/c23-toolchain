// FEATURES: libc.locale.setlocale
// EXIT: 0
// MODE: run
#include <locale.h>

/* C23 7.11.1.1: only the LC_* categories are valid; a category outside
   that set cannot be selected. POSIX specifies NULL (EINVAL) here and
   glibc follows it; -1 is not any LC_* value. */
int main(void) {
  if (setlocale(-1, "C") != 0) return 1;
  return 0;
}
