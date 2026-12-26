// FEATURES: libc.uchar.c8rtomb
// MODE: run
// EXIT: 0
// c8rtomb: a multi-byte character is fed one char8_t unit per call
// (C23 7.30.1.1.1).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char buf[8];
  mbstate_t ps = {0};
  /* U+00E9 = C3 A9: the first unit produces no output yet */
  if (c8rtomb(buf, (char8_t)0xC3, &ps) != 0) return 1;
  /* the second unit completes the character: 2 bytes */
  if (c8rtomb(buf, (char8_t)0xA9, &ps) != 2) return 2;
  if ((unsigned char)buf[0] != 0xC3 || (unsigned char)buf[1] != 0xA9) return 3;
  /* U+1F600 = F0 9F 98 80: four units */
  ps = (mbstate_t){0};
  if (c8rtomb(buf, (char8_t)0xF0, &ps) != 0) return 4;
  if (c8rtomb(buf, (char8_t)0x9F, &ps) != 0) return 5;
  if (c8rtomb(buf, (char8_t)0x98, &ps) != 0) return 6;
  if (c8rtomb(buf, (char8_t)0x80, &ps) != 4) return 7;
  if ((unsigned char)buf[0] != 0xF0 || (unsigned char)buf[1] != 0x9F ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 8;
  return 0;
}
