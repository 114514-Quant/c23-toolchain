// FEATURES: libc.wctype.wctype_t libc.wctype.wctrans_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* wint_t, wctype_t, wctrans_t and WEOF (C23 7.30.1). */
#include <wctype.h>

int main(void) {
  /* WEOF expands to a constant of type wint_t */
  if (_Generic(WEOF, wint_t: 1, default: 0) != 1) return 1;
  /* WEOF does not correspond to any member of the character set */
  if (WEOF == (wint_t)0) return 2;
  if (WEOF == (wint_t)'A') return 3;
  /* wint_t is unsigned */
  wint_t w = 0;
  w = w - 1;
  if (!(w > 0)) return 4;
  /* wctype_t and wctrans_t are unsigned */
  wctype_t d = 0;
  d = d - 1;
  if (!(d > 0)) return 5;
  wctrans_t t = 0;
  t = t + 0;
  if (t != 0) return 6;
  /* wint_t holds wide characters */
  wint_t x = L'Q';
  if (x != (wint_t)L'Q') return 7;
  return 0;
}
