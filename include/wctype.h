/* <wctype.h> — wide-character classification and case mapping ("C" locale). C23. */
#ifndef _WCTYPE_H
#define _WCTYPE_H

/* wint_t and WEOF are also defined by <wchar.h>; both headers spell them
   identically (wchar_t is int, UTF-32; wint_t is its unsigned counterpart). */
typedef unsigned int wint_t;
typedef unsigned long wctype_t;   /* character-class descriptor */
typedef unsigned long wctrans_t;  /* case-mapping descriptor */

#define WEOF ((wint_t)0xffffffffu)

int iswalnum(wint_t wc);
int iswalpha(wint_t wc);
int iswblank(wint_t wc);
int iswcntrl(wint_t wc);
int iswdigit(wint_t wc);
int iswgraph(wint_t wc);
int iswlower(wint_t wc);
int iswprint(wint_t wc);
int iswpunct(wint_t wc);
int iswspace(wint_t wc);
int iswupper(wint_t wc);
int iswxdigit(wint_t wc);

int iswctype(wint_t wc, wctype_t desc);
wctype_t wctype(const char *property);

wint_t towlower(wint_t wc);
wint_t towupper(wint_t wc);
wint_t towctrans(wint_t wc, wctrans_t desc);
wctrans_t wctrans(const char *property);

#endif /* _WCTYPE_H */
