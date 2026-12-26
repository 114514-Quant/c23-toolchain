// FEATURES: libc.wctype.wctype libc.wctype.iswctype
// MODE: run
// EXIT: 0
#include <ctype.h>
#include <wctype.h>

int main(void) {
  int (*fn[12])(wint_t) = {
    iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph,
    iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit
  };
  const char *nm[12] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit"
  };
  wctype_t d[12];
  int i, j;
  long c;
  for (i = 0; i < 12; i++) {
    d[i] = wctype(nm[i]);
    if (d[i] == 0) return 10 + i;
    for (c = 0; c < 256; c++)
      if (!!iswctype((wint_t)c, d[i]) != !!fn[i]((wint_t)c)) return 20 + i;
    if (iswctype((wint_t)WEOF, d[i])) return 40 + i;
  }
  for (i = 0; i < 12; i++)
    for (j = i + 1; j < 12; j++)
      if (d[i] == d[j]) return 7;
  if (wctype("bogus") != 0) return 8;
  if (wctype("") != 0) return 9;
  return 0;
}
