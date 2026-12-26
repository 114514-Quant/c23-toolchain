// FEATURES: libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// c32rtomb: UTF-8 encoding of BMP and astral scalars (C23 7.30.1.1.5,
// __STDC_UTF_32__).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char buf[8];
  mbstate_t ps = {0};
  /* U+00E9 = C3 A9 */
  if (c32rtomb(buf, 0xE9, &ps) != 2) return 1;
  if ((unsigned char)buf[0] != 0xC3 || (unsigned char)buf[1] != 0xA9) return 2;
  /* U+20AC = E2 82 AC */
  if (c32rtomb(buf, 0x20AC, &ps) != 3) return 3;
  if ((unsigned char)buf[0] != 0xE2 || (unsigned char)buf[1] != 0x82 ||
      (unsigned char)buf[2] != 0xAC) return 4;
  /* U+1F600 = F0 9F 98 80 */
  if (c32rtomb(buf, 0x1F600, &ps) != 4) return 5;
  if ((unsigned char)buf[0] != 0xF0 || (unsigned char)buf[1] != 0x9F ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 6;
  return 0;
}
