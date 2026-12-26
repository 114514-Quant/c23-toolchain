// FEATURES: libc.wctype.iswctype libc.wctype.wctype
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* iswctype(wc, wctype(name)) agrees with the named isw<name> function. */
int main(void) {
  int (*fns[12])(wint_t) = {
    iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph,
    iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit
  };
  const char *props[12] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit"
  };
  for (int i = 0; i < 12; i++) {
    wctype_t desc = wctype(props[i]);
    if (desc == 0) return 1;
    for (wint_t c = 0; c < 128; c++)
      if (!!iswctype(c, desc) != !!fns[i](c)) return 2;
  }
  return 0;
}
