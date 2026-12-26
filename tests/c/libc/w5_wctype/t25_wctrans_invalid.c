// FEATURES: libc.wctype.wctrans
// MODE: run
// EXIT: 0
// ORACLE: any
/* wctrans() returns zero for names that do not identify a valid mapping. */
#include <wctype.h>

int main(void) {
  if (wctrans("") != 0) return 1;
  if (wctrans("lower") != 0) return 2;
  if (wctrans("upper") != 0) return 3;
  if (wctrans("TOLOWER") != 0) return 4;
  if (wctrans("tolowerx") != 0) return 5;
  if (wctrans("tolower ") != 0) return 6;
  return 0;
}
