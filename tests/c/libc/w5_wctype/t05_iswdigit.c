// FEATURES: libc.wctype.iswdigit
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswdigit in the "C" locale: exactly 0-9. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9');
    if (!!iswdigit(c) != want) return 1;
  }
  if (!iswdigit(L'0') || !iswdigit(L'5') || !iswdigit(L'9')) return 2;
  if (iswdigit(L'/') || iswdigit(L':') || iswdigit(L'a') || iswdigit(L' ')) return 3;
  if (iswdigit(0x660)) return 4;  /* ARABIC-INDIC DIGIT ZERO is not a C-locale digit */
  if (iswdigit(WEOF)) return 5;
  return 0;
}
