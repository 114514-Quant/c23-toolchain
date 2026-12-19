// FEATURES: libc.wctype.iswblank
// iswblank over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c == ' ' || c == '\t');
    if (!!iswblank(c) != want) return 1;
  }
  if (iswblank(WEOF)) return 2;
  if (!iswblank(' ') || !iswblank('\t')) return 3;
  if (iswblank('\n') || iswblank('x') || iswblank(0)) return 4;
  return 0;
}
