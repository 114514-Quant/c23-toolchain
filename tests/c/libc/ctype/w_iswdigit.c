// FEATURES: libc.wctype.iswdigit
// iswdigit over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9');
    if (!!iswdigit(c) != want) return 1;
  }
  if (iswdigit(WEOF)) return 2;
  if (!iswdigit('0') || !iswdigit('9')) return 3;
  if (iswdigit('a') || iswdigit('/') || iswdigit(':')) return 4;
  return 0;
}
