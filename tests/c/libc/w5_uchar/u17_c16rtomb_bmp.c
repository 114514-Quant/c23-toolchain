// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// c16rtomb: BMP scalars outside the basic range (C23 7.30.1.1.3,
// __STDC_UTF_16__).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char buf[8];
  mbstate_t ps = {0};
  /* U+00E9 -> C3 A9 */
  if (c16rtomb(buf, (char16_t)0xE9, &ps) != 2) return 1;
  if ((unsigned char)buf[0] != 0xC3 || (unsigned char)buf[1] != 0xA9) return 2;
  /* U+20AC -> E2 82 AC */
  if (c16rtomb(buf, (char16_t)0x20AC, &ps) != 3) return 3;
  if ((unsigned char)buf[0] != 0xE2 || (unsigned char)buf[1] != 0x82 ||
      (unsigned char)buf[2] != 0xAC) return 4;
  return 0;
}
