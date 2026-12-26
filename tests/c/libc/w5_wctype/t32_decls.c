// FEATURES: libc.wctype.iswalnum libc.wctype.iswalpha libc.wctype.iswblank libc.wctype.iswcntrl libc.wctype.iswdigit libc.wctype.iswgraph libc.wctype.iswlower libc.wctype.iswprint libc.wctype.iswpunct libc.wctype.iswspace libc.wctype.iswupper libc.wctype.iswxdigit libc.wctype.iswctype libc.wctype.wctype libc.wctype.towlower libc.wctype.towupper libc.wctype.towctrans libc.wctype.wctrans
// MODE: compile
#include <wctype.h>

int (*const classes[])(wint_t) = {
  iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph,
  iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit
};
wint_t (*const maps[])(wint_t) = { towlower, towupper };
wctype_t (*const get_class)(const char *) = wctype;
wctrans_t (*const get_trans)(const char *) = wctrans;
int (*const test_class)(wint_t, wctype_t) = iswctype;
wint_t (*const map_trans)(wint_t, wctrans_t) = towctrans;

int main(void) {
  wctype_t d = get_class("alpha");
  wctrans_t t = get_trans("tolower");
  return (classes[0] == 0 || maps[0] == 0) && (d == 0 || t == 0) ? 1 : 0;
}
