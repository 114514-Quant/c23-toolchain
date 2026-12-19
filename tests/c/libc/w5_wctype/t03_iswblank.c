// FEATURES: libc.wctype.iswblank
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswblank in the "C" locale is exactly space and tab. */
int main(void) {
  if (!iswblank(L' ') || !iswblank(L'\t')) return 1;
  if (iswblank(L'\n') || iswblank(L'\v') || iswblank(L'\f') || iswblank(L'\r')) return 2;
  if (iswblank(L'a') || iswblank(L'0') || iswblank(0) || iswblank(0xA0)) return 3;
  if (iswblank(WEOF)) return 4;
  for (wint_t c = 0; c < 128; c++) {
    int want = (c == ' ' || c == '\t');
    if (!!iswblank(c) != want) return 5;
  }
  return 0;
}
