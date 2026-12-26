// FEATURES: libc.wctype.iswlower
// iswlower over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 'a' && c <= 'z');
    if (!!iswlower(c) != want) return 1;
  }
  if (iswlower(WEOF)) return 2;
  if (!iswlower('a') || !iswlower('z')) return 3;
  if (iswlower('A') || iswlower('0') || iswlower('_')) return 4;
  return 0;
}
