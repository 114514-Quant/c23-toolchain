/* <wctype.h> implementation — wide-character classification and case mapping.
 *
 * Only the "C" locale exists in this library (docs/DESIGN.md §2); wchar_t is
 * UTF-32 and wint_t its unsigned counterpart.  In the "C" locale exactly the
 * 7-bit ASCII characters belong to a class, so every wint_t outside 0..127
 * (including WEOF) is in no class and maps to itself.
 *
 * wctype()/wctrans() return small nonzero codes as descriptors; the class
 * codes are single bits so they are pairwise distinct, as the tests require.
 * The implementation is self-contained: it calls no function from another
 * libc module, so it links even while sibling Wave-2 modules are missing.
 */
#include <wctype.h>

/* Class descriptor bits (wctype_t values). */
#define _C23_W_ALNUM   ((wctype_t)1 << 0)
#define _C23_W_ALPHA   ((wctype_t)1 << 1)
#define _C23_W_UPPER   ((wctype_t)1 << 2)
#define _C23_W_LOWER   ((wctype_t)1 << 3)
#define _C23_W_DIGIT   ((wctype_t)1 << 4)
#define _C23_W_XDIGIT  ((wctype_t)1 << 5)
#define _C23_W_BLANK   ((wctype_t)1 << 6)
#define _C23_W_CNTRL   ((wctype_t)1 << 7)
#define _C23_W_GRAPH   ((wctype_t)1 << 8)
#define _C23_W_PRINT   ((wctype_t)1 << 9)
#define _C23_W_PUNCT   ((wctype_t)1 << 10)
#define _C23_W_SPACE   ((wctype_t)1 << 11)

/* Case-mapping descriptor codes (wctrans_t values). */
#define _C23_T_LOWER   ((wctrans_t)1)
#define _C23_T_UPPER   ((wctrans_t)2)

int iswalnum(wint_t wc) { return iswalpha(wc) || iswdigit(wc); }
int iswalpha(wint_t wc) { return iswlower(wc) || iswupper(wc); }
int iswblank(wint_t wc) { return wc == (wint_t)' ' || wc == (wint_t)'\t'; }
int iswcntrl(wint_t wc) { return wc < 0x20 || wc == 0x7F; }
int iswdigit(wint_t wc) { return wc >= (wint_t)'0' && wc <= (wint_t)'9'; }
int iswgraph(wint_t wc) { return wc > 0x20 && wc < 0x7F; }
int iswlower(wint_t wc) { return wc >= (wint_t)'a' && wc <= (wint_t)'z'; }
int iswprint(wint_t wc) { return wc >= 0x20 && wc < 0x7F; }
int iswpunct(wint_t wc) { return iswgraph(wc) && !iswalnum(wc); }
int iswspace(wint_t wc) { return wc == (wint_t)' ' || (wc >= 0x09 && wc <= 0x0D); }
int iswupper(wint_t wc) { return wc >= (wint_t)'A' && wc <= (wint_t)'Z'; }
int iswxdigit(wint_t wc) {
  return iswdigit(wc) || (wc >= (wint_t)'A' && wc <= (wint_t)'F') ||
         (wc >= (wint_t)'a' && wc <= (wint_t)'f');
}

wint_t towlower(wint_t wc) { return iswupper(wc) ? wc + ('a' - 'A') : wc; }
wint_t towupper(wint_t wc) { return iswlower(wc) ? wc - ('a' - 'A') : wc; }

/* Compare property against a known name without depending on <string.h>. */
static int name_eq(const char *property, const char *name) {
  while (*property == *name && *name != '\0') {
    property++;
    name++;
  }
  return *property == *name;
}

wctype_t wctype(const char *property) {
  static const struct { const char *name; wctype_t desc; } table[] = {
    { "alnum",  _C23_W_ALNUM  },
    { "alpha",  _C23_W_ALPHA  },
    { "blank",  _C23_W_BLANK  },
    { "cntrl",  _C23_W_CNTRL  },
    { "digit",  _C23_W_DIGIT  },
    { "graph",  _C23_W_GRAPH  },
    { "lower",  _C23_W_LOWER  },
    { "print",  _C23_W_PRINT  },
    { "punct",  _C23_W_PUNCT  },
    { "space",  _C23_W_SPACE  },
    { "upper",  _C23_W_UPPER  },
    { "xdigit", _C23_W_XDIGIT },
  };
  if (property == 0)
    return 0;
  for (unsigned long i = 0; i < sizeof table / sizeof table[0]; i++)
    if (name_eq(property, table[i].name))
      return table[i].desc;
  return 0;
}

int iswctype(wint_t wc, wctype_t desc) {
  switch (desc) {
  case _C23_W_ALNUM:  return iswalnum(wc);
  case _C23_W_ALPHA:  return iswalpha(wc);
  case _C23_W_BLANK:  return iswblank(wc);
  case _C23_W_CNTRL:  return iswcntrl(wc);
  case _C23_W_DIGIT:  return iswdigit(wc);
  case _C23_W_GRAPH:  return iswgraph(wc);
  case _C23_W_LOWER:  return iswlower(wc);
  case _C23_W_PRINT:  return iswprint(wc);
  case _C23_W_PUNCT:  return iswpunct(wc);
  case _C23_W_SPACE:  return iswspace(wc);
  case _C23_W_UPPER:  return iswupper(wc);
  case _C23_W_XDIGIT: return iswxdigit(wc);
  default:            return 0;
  }
}

wctrans_t wctrans(const char *property) {
  if (property != 0 && name_eq(property, "tolower"))
    return _C23_T_LOWER;
  if (property != 0 && name_eq(property, "toupper"))
    return _C23_T_UPPER;
  return 0;
}

wint_t towctrans(wint_t wc, wctrans_t desc) {
  if (desc == _C23_T_LOWER)
    return towlower(wc);
  if (desc == _C23_T_UPPER)
    return towupper(wc);
  return wc;
}
