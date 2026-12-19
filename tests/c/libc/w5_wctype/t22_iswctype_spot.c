// FEATURES: libc.wctype.iswctype
// MODE: run
// EXIT: 0
// ORACLE: any
/* Spot checks of iswctype against manually derived classes. */
#include <wctype.h>

int main(void) {
  if (!iswctype(L'5', wctype("digit"))) return 1;
  if (iswctype(L'x', wctype("digit"))) return 2;
  if (!iswctype(L'f', wctype("xdigit"))) return 3;
  if (iswctype(L'g', wctype("xdigit"))) return 4;
  if (!iswctype(L'\t', wctype("blank"))) return 5;
  if (iswctype(L'\n', wctype("blank"))) return 6;
  if (!iswctype(L'\v', wctype("space"))) return 7;
  if (iswctype(L'a', wctype("space"))) return 8;
  if (!iswctype(L'a', wctype("lower"))) return 9;
  if (iswctype(L'A', wctype("lower"))) return 10;
  if (!iswctype(L'Z', wctype("upper"))) return 11;
  if (!iswctype(L'@', wctype("punct"))) return 12;
  if (iswctype(L'@', wctype("alnum"))) return 13;
  if (!iswctype(L'~', wctype("print"))) return 14;
  if (iswctype(L'\x01', wctype("print"))) return 15;
  if (!iswctype(L'\x01', wctype("cntrl"))) return 16;
  if (!iswctype(L'a', wctype("alpha"))) return 17;
  if (iswctype(L'3', wctype("alpha"))) return 18;
  if (!iswctype(L'3', wctype("alnum"))) return 19;
  if (!iswctype(L'~', wctype("graph"))) return 20;
  if (iswctype(L' ', wctype("graph"))) return 21;
  return 0;
}
