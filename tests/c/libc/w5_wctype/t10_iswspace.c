// FEATURES: libc.wctype.iswspace
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswspace in the "C" locale: space, tab, newline, vertical tab,
   form feed, carriage return. */
int main(void) {
  if (!iswspace(L' ') || !iswspace(L'\t') || !iswspace(L'\n')) return 1;
  if (!iswspace(L'\v') || !iswspace(L'\f') || !iswspace(L'\r')) return 2;
  if (iswspace(L'a') || iswspace(L'0') || iswspace(0)) return 3;
  /* C locale: no Unicode whitespace beyond the basic set */
  if (iswspace(0xA0) || iswspace(0x2028) || iswspace(0x2029)) return 4;
  if (iswspace(WEOF)) return 5;
  for (wint_t c = 0; c < 128; c++) {
    int want = (c == ' ' || (c >= 0x09 && c <= 0x0D));
    if (want != !!iswspace(c)) return 6;
  }
  return 0;
}
