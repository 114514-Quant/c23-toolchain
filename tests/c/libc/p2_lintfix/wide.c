// p2/strdedup/wide: wide/unicode literals are deduplicated per element width
// (str1.1 / str1.2 / str1.4); literals of different widths never merge.
// FEATURES: lang.lex.string-prefix lang.expr.string-literal-obj libc.uchar.char16_t libc.uchar.char32_t
#include <stdio.h>
#include <stddef.h>
#include <uchar.h>
int main(void) {
  // same-width duplicates merge within the TU
  const wchar_t *w1 = L"wide text";
  const wchar_t *w2 = L"wide text";
  if (w1 != w2) return 1;
  if (w1[0] != 'w' || w1[4] != ' ' || w1[9] != 0) return 1;

  const char16_t *c1 = u"char16";
  const char16_t *c2 = u"char16";
  if (c1 != c2) return 3;
  if (c1[0] != 'c' || c1[5] != '6' || c1[6] != 0) return 3;

  const char32_t *C1 = U"char32";
  const char32_t *C2 = U"char32";
  if (C1 != C2) return 5;
  if (C1[0] != 'c' || C1[6] != 0) return 5;

  const unsigned char *u1 = (const unsigned char *)u8"char8";
  const unsigned char *u2 = (const unsigned char *)u8"char8";
  if (u1 != u2) return 7;
  if (u1[0] != 'c' || u1[5] != 0) return 7;

  // different element widths live in different merge sections: never equal
  if ((const void *)w1 == (const void *)c1) return 9;
  if ((const void *)w1 == (const void *)u1) return 10;
  if ((const void *)c1 == (const void *)u1) return 11;
  if ((const void *)C1 == (const void *)u1) return 12;
  // same bytes, same width -> merged even across prefix kinds (u8 vs plain char)
  const char *p = "char8";
  if ((const void *)p != (const void *)u1) return 13;
  return 0;
}
