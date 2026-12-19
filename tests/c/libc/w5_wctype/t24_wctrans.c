// FEATURES: libc.wctype.wctrans
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

int main(void) {
  wctrans_t lo = wctrans("tolower");
  wctrans_t up = wctrans("toupper");
  if (lo == 0) return 1;
  if (up == 0) return 2;
  if (lo == up) return 3;
  if (wctrans("tolower") != lo) return 4;
  if (wctrans("toupper") != up) return 5;
  return 0;
}
