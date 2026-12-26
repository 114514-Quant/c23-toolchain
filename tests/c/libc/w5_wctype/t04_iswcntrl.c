// FEATURES: libc.wctype.iswcntrl
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswcntrl in the "C" locale: 0x00-0x1F and 0x7F. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c < 0x20 || c == 0x7F);
    if (!!iswcntrl(c) != want) return 1;
  }
  if (!iswcntrl(0) || !iswcntrl(1) || !iswcntrl(0x1F) || !iswcntrl(0x7F)) return 2;
  if (iswcntrl(L' ') || iswcntrl(L'~') || iswcntrl(L'a') || iswcntrl(0x7E)) return 3;
  if (iswcntrl(0x80) || iswcntrl(0xFF) || iswcntrl(0x2029)) return 4;
  if (iswcntrl(WEOF)) return 5;
  return 0;
}
