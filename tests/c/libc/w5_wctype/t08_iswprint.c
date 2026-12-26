// FEATURES: libc.wctype.iswprint
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswprint in the "C" locale: 0x20-0x7E. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c >= 0x20 && c < 0x7F);
    if (!!iswprint(c) != want) return 1;
  }
  if (!iswprint(L' ') || !iswprint(L'~') || !iswprint(L'0')) return 2;
  if (iswprint(0) || iswprint(1) || iswprint(0x1F) || iswprint(0x7F)) return 3;
  if (iswprint(0x80) || iswprint(0x2029)) return 4;
  if (iswprint(WEOF)) return 5;
  return 0;
}
