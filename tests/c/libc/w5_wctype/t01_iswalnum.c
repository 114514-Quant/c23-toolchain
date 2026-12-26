// FEATURES: libc.wctype.iswalnum
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: in the "C" locale the wide classification of the basic
   character set matches 7.4; every other value (including WEOF) is
   unclassified. */
int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!iswalnum(c) != want) return 1;
  }
  if (iswalnum(WEOF)) return 2;
  wint_t highs[] = {0x80, 0xA0, 0xFF, 0x1F600};
  for (int i = 0; i < 4; i++)
    if (iswalnum(highs[i])) return 3;
  wint_t yes[] = {L'a', L'Z', L'7', L'q'};
  for (int i = 0; i < 4; i++)
    if (!iswalnum(yes[i])) return 4;
  wint_t no[] = {L' ', L'_', L'\n', 0};
  for (int i = 0; i < 4; i++)
    if (iswalnum(no[i])) return 5;
  return 0;
}
