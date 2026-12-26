// FEATURES: libc.wctype.iswprint
// iswprint over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 0x20 && c <= 0x7E);
    if (!!iswprint(c) != want) return 1;
  }
  if (iswprint(WEOF)) return 2;
  if (!iswprint(' ') || !iswprint('~') || !iswprint('0')) return 3;
  if (iswprint(0) || iswprint(127) || iswprint('\n')) return 4;
  return 0;
}
