// FEATURES: libc.wctype.iswpunct
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswpunct in the "C" locale: printing characters other than
   space, letter and digit. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    int punct = (c > 0x20 && c < 0x7F) && !alnum;
    if (punct != !!iswpunct(c)) return 1;
  }
  if (!iswpunct(L'!') || !iswpunct(L'@') || !iswpunct(L'~') || !iswpunct(L'_')) return 2;
  if (iswpunct(L' ') || iswpunct(L'a') || iswpunct(L'0') || iswpunct(L'\n')) return 3;
  if (iswpunct(WEOF)) return 4;
  return 0;
}
