// FEATURES: libc.wctype.towupper
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.3.2: towupper maps a-z to A-Z in the "C" locale, everything else
   (including WEOF) is returned unchanged. */
int main(void) {
  if (towupper(L'a') != L'A') return 1;
  if (towupper(L'z') != L'Z') return 2;
  if (towupper(L'q') != L'Q') return 3;
  if (towupper(L'A') != L'A') return 4;
  if (towupper(L'5') != L'5') return 5;
  if (towupper(L'{') != L'{') return 6;
  if (towupper(WEOF) != WEOF) return 7;
  return 0;
}
