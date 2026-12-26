// FEATURES: libc.wctype.towlower libc.wctype.towupper
// MODE: run
// EXIT: 0
// ORACLE: any
/* towlower/towupper agree with tolower/toupper over the basic set. */
#include <ctype.h>
#include <wctype.h>

int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    if (towlower(c) != (wint_t)tolower((int)c)) return 1;
    if (towupper(c) != (wint_t)toupper((int)c)) return 2;
  }
  return 0;
}
