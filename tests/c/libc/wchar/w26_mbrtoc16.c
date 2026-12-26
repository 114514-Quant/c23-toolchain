// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// ORACLE: none
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char16_t c16 = 0;
  size_t r;

  /* ASCII: one byte per unit */
  r = mbrtoc16(&c16, "A", 1, &ps);
  if (r != 1 || c16 != 0x41) return 1;

  /* U+20AC = E2 82 AC: BMP character, 3 bytes */
  r = mbrtoc16(&c16, "\xe2\x82\xac", 3, &ps);
  if (r != 3 || c16 != 0x20ac) return 2;

  /* U+1F600 = F0 9F 98 80: astral character -> UTF-16 surrogate pair */
  r = mbrtoc16(&c16, "\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4) return 3;               /* all 4 bytes consumed */
  if (c16 != 0xd83d) return 4;        /* high surrogate stored */
  r = mbrtoc16(&c16, 0, 0, &ps);      /* next call: no input consumed */
  if (r != (size_t)-3) return 5;
  if (c16 != 0xde00) return 6;        /* low surrogate */

  /* incomplete sequence */
  r = mbrtoc16(&c16, "\xe2\x82", 2, &ps);
  if (r != (size_t)-2) return 7;

  /* invalid sequence */
  r = mbrtoc16(&c16, "\xff", 1, &ps);
  if (r != (size_t)-1) return 8;
  return 0;
}
