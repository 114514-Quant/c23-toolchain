// FEATURES: libc.wctype.iswalpha
// iswalpha over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!iswalpha(c) != want) return 1;
  }
  if (iswalpha(WEOF)) return 2;
  if (!iswalpha('Q') || !iswalpha('q')) return 3;
  if (iswalpha('5') || iswalpha('_') || iswalpha(' ')) return 4;
  return 0;
}
