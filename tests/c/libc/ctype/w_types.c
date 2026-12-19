// FEATURES: libc.wchar.wint_t libc.wctype.wctype_t libc.wctype.wctrans_t
// MODE: compile
#include <ctype.h>
#include <wctype.h>

wint_t (*const maps[])(wint_t) = { towlower, towupper };
wint_t (*const maps2[])(wint_t, wctrans_t) = { towctrans };
int (*const classes[])(wint_t) = {
  iswalnum, iswalpha, iswblank, iswcntrl, iswdigit,
  iswgraph, iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit
};
int (*const cls2[])(wint_t, wctype_t) = { iswctype };
wctype_t (*const mkcls[])(const char *) = { wctype };
wctrans_t (*const mkmap[])(const char *) = { wctrans };

int main(void) {
  wint_t w = (wint_t)-1;
  wctype_t d = 0;
  wctrans_t t = 0;
  return (w == 0 || d != 0 || t != 0);
}
