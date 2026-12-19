// FEATURES: libc.wctype.towlower
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.3.1: towlower maps A-Z to a-z in the "C" locale, everything else
   (including WEOF) is returned unchanged. */
int main(void) {
  if (towlower(L'A') != L'a') return 1;
  if (towlower(L'Z') != L'z') return 2;
  if (towlower(L'M') != L'm') return 3;
  if (towlower(L'a') != L'a') return 4;
  if (towlower(L'0') != L'0') return 5;
  if (towlower(L'[') != L'[') return 6;
  if (towlower(L' ') != L' ') return 7;
  if (towlower(0) != 0) return 8;
  if (towlower(WEOF) != WEOF) return 9;
  return 0;
}
