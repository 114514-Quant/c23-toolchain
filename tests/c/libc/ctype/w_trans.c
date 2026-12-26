// FEATURES: libc.wctype.wctrans libc.wctype.towctrans
// MODE: run
#include <ctype.h>
#include <wctype.h>

int main(void) {
  wint_t c;
  wctrans_t lo = wctrans("tolower");
  wctrans_t up = wctrans("toupper");
  if (lo == 0 || up == 0) return 1;
  if (lo == up) return 2;
  for (c = 0; c < 256; c++) {
    if (towctrans(c, lo) != towlower(c)) return 3;
    if (towctrans(c, up) != towupper(c)) return 4;
  }
  if (towctrans((wint_t)WEOF, lo) != WEOF) return 5;
  if (wctrans("bogus") != 0) return 6;
  if (wctrans("") != 0) return 7;
  return 0;
}
