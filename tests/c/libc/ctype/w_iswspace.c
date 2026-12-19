// FEATURES: libc.wctype.iswspace
// iswspace over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c == ' ' || (c >= 0x09 && c <= 0x0D));
    if (!!iswspace(c) != want) return 1;
  }
  if (iswspace(WEOF)) return 2;
  if (!iswspace(' ') || !iswspace('\t') || !iswspace('\n') || !iswspace('\v') || !iswspace('\f') || !iswspace('\r')) return 3;
  if (iswspace('a') || iswspace(0) || iswspace('_')) return 4;
  return 0;
}
