// FEATURES: libc.wctype.iswalnum libc.wctype.iswalpha libc.wctype.iswblank libc.wctype.iswcntrl libc.wctype.iswdigit libc.wctype.iswgraph libc.wctype.iswlower libc.wctype.iswprint libc.wctype.iswpunct libc.wctype.iswspace libc.wctype.iswupper libc.wctype.iswxdigit
// MODE: run
// EXIT: 0
// ORACLE: any
/* Class partition relations over the basic set (C23 7.30). */
#include <wctype.h>

int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int alnum = !!iswalnum(c), alpha = !!iswalpha(c), blank = !!iswblank(c);
    int cntrl = !!iswcntrl(c), digit = !!iswdigit(c), graph = !!iswgraph(c);
    int lower = !!iswlower(c), print = !!iswprint(c), punct = !!iswpunct(c);
    int space = !!iswspace(c), upper = !!iswupper(c), xdigit = !!iswxdigit(c);
    /* exactly one of cntrl / print */
    if (cntrl == print) return 1;
    /* print = graph + space; graph = print - space */
    if (print != (graph || c == L' ')) return 2;
    if (graph != (print && !space)) return 3;
    /* alnum = alpha + digit; graph = alnum + punct */
    if (alnum != (alpha || digit)) return 4;
    if (graph != (alnum || punct)) return 5;
    /* space and graph are disjoint; only ' ' is both space and print */
    if (space && graph) return 6;
    if (space && print && c != L' ') return 7;
    /* subset relations */
    if (blank && !space) return 8;
    if (digit && !xdigit) return 9;
    if (digit && !alnum) return 10;
    if ((lower || upper) && !alpha) return 11;
    if (punct && (space || alnum)) return 12;
  }
  return 0;
}
