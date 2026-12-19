// FEATURES: libc.wctype.iswalnum libc.wctype.iswalpha libc.wctype.iswblank libc.wctype.iswcntrl libc.wctype.iswdigit libc.wctype.iswgraph libc.wctype.iswlower libc.wctype.iswprint libc.wctype.iswpunct libc.wctype.iswspace libc.wctype.iswupper libc.wctype.iswxdigit
// MODE: run
// EXIT: 0
// ORACLE: any
/* The wide class functions agree with their 7.4 counterparts. */
#include <ctype.h>
#include <wctype.h>

int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    if (!!iswalpha(c) != !!isalpha((int)c)) return 1;
    if (!!iswalnum(c) != !!isalnum((int)c)) return 2;
    if (!!iswblank(c) != !!isblank((int)c)) return 3;
    if (!!iswcntrl(c) != !!iscntrl((int)c)) return 4;
    if (!!iswdigit(c) != !!isdigit((int)c)) return 5;
    if (!!iswgraph(c) != !!isgraph((int)c)) return 6;
    if (!!iswlower(c) != !!islower((int)c)) return 7;
    if (!!iswprint(c) != !!isprint((int)c)) return 8;
    if (!!iswpunct(c) != !!ispunct((int)c)) return 9;
    if (!!iswspace(c) != !!isspace((int)c)) return 10;
    if (!!iswupper(c) != !!isupper((int)c)) return 11;
    if (!!iswxdigit(c) != !!isxdigit((int)c)) return 12;
  }
  return 0;
}
