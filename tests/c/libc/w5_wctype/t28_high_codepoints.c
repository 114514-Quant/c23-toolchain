// FEATURES: libc.wctype.iswalpha libc.wctype.iswspace libc.wctype.iswprint libc.wctype.towlower libc.wctype.towupper
// MODE: run
// EXIT: 0
// ORACLE: any
/* Code points outside the basic set are unclassified in the "C" locale. */
#include <wctype.h>

int main(void) {
  wint_t highs[] = {0x80, 0xA0, 0xFF, 0xE9, 0x100, 0x20AC, 0x1F600, 0x10FFFF};
  for (int i = 0; i < 8; i++) {
    wint_t c = highs[i];
    if (iswalnum(c) || iswalpha(c) || iswblank(c) || iswcntrl(c)) return 1;
    if (iswdigit(c) || iswgraph(c) || iswlower(c) || iswprint(c)) return 2;
    if (iswpunct(c) || iswspace(c) || iswupper(c) || iswxdigit(c)) return 3;
    if (towlower(c) != c) return 4;
    if (towupper(c) != c) return 5;
  }
  return 0;
}
