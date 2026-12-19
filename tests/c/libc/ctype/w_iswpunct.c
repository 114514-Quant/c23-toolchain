// FEATURES: libc.wctype.iswpunct
// iswpunct over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    int want = (c >= 0x21 && c <= 0x7E) && !alnum;
    if (!!iswpunct(c) != want) return 1;
  }
  if (iswpunct(WEOF)) return 2;
  if (!iswpunct('!') || !iswpunct('@') || !iswpunct('~')) return 3;
  if (iswpunct('a') || iswpunct('0') || iswpunct(' ') || iswpunct(0)) return 4;
  return 0;
}
