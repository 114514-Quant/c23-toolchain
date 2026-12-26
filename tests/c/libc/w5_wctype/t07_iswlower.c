// FEATURES: libc.wctype.iswlower
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswlower in the "C" locale: exactly a-z. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c >= 'a' && c <= 'z');
    if (!!iswlower(c) != want) return 1;
  }
  if (!iswlower(L'a') || !iswlower(L'z') || !iswlower(L'm')) return 2;
  if (iswlower(L'A') || iswlower(L'Z') || iswlower(L'3') || iswlower(L'_')) return 3;
  if (iswlower(0xE9) || iswlower(0x131)) return 4;  /* no C-locale letters beyond ASCII */
  if (iswlower(WEOF)) return 5;
  return 0;
}
