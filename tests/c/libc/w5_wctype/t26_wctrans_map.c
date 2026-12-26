// FEATURES: libc.wctype.towctrans libc.wctype.towlower libc.wctype.towupper
// MODE: run
// EXIT: 0
// ORACLE: any
/* towctrans(wc, wctrans("tolower")) == towlower(wc), likewise for upper. */
#include <wctype.h>

int main(void) {
  wctrans_t lo = wctrans("tolower");
  wctrans_t up = wctrans("toupper");
  if (lo == 0 || up == 0) return 1;
  for (wint_t c = 0; c < 128; c++) {
    if (towctrans(c, lo) != towlower(c)) return 2;
    if (towctrans(c, up) != towupper(c)) return 3;
  }
  if (towctrans(L'A', lo) != L'a') return 4;
  if (towctrans(L'z', up) != L'Z') return 5;
  return 0;
}
