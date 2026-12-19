// FEATURES: libc.wctype.towctrans
// MODE: run
// EXIT: 0
// ORACLE: any
/* WEOF maps to WEOF. */
#include <wctype.h>

int main(void) {
  if (towctrans(WEOF, wctrans("tolower")) != WEOF) return 1;
  if (towctrans(WEOF, wctrans("toupper")) != WEOF) return 2;
  return 0;
}
