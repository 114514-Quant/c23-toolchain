// FEATURES: libc.wctype.iswcntrl
// iswcntrl over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c < 0x20 || c == 0x7F);
    if (!!iswcntrl(c) != want) return 1;
  }
  if (iswcntrl(WEOF)) return 2;
  if (!iswcntrl(0) || !iswcntrl(27) || !iswcntrl(127)) return 3;
  if (iswcntrl(' ') || iswcntrl('a') || iswcntrl('0')) return 4;
  return 0;
}
