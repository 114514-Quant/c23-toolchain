// FEATURES: libc.wctype.wctype
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

int main(void) {
  if (wctype("") != 0) return 1;
  if (wctype("ALNUM") != 0) return 2;
  if (wctype("Alnum") != 0) return 3;
  if (wctype("alnumx") != 0) return 4;
  if (wctype("alnum ") != 0) return 5;
  if (wctype("nosuch") != 0) return 6;
  return 0;
}
