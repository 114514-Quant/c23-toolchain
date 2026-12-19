// FEATURES: libc.wctype.iswalnum libc.wctype.iswalpha libc.wctype.iswblank libc.wctype.iswcntrl libc.wctype.iswdigit libc.wctype.iswgraph libc.wctype.iswlower libc.wctype.iswprint libc.wctype.iswpunct libc.wctype.iswspace libc.wctype.iswupper libc.wctype.iswxdigit libc.wctype.towlower libc.wctype.towupper
// MODE: run
// EXIT: 0
#include <ctype.h>
#include <wctype.h>

int main(void) {
  if (iswalnum(WEOF) || iswalpha(WEOF) || iswblank(WEOF) || iswcntrl(WEOF) || iswdigit(WEOF) ||
      iswgraph(WEOF) || iswlower(WEOF) || iswprint(WEOF) || iswpunct(WEOF) || iswspace(WEOF) ||
      iswupper(WEOF) || iswxdigit(WEOF)) return 1;
  if (towlower(WEOF) != WEOF || towupper(WEOF) != WEOF) return 2;
  return 0;
}
