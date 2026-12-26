// FEATURES: libc.wchar.wcrtomb libc.wchar.mbrlen
// MODE: run
// EXIT: 0
// ORACLE: none
// wcrtomb with UTF-8 multibyte output; mbrlen on UTF-8 sequences.
#include <wchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  size_t r;
  /* U+00E9 -> C3 A9 */
  r = wcrtomb(buf, (wchar_t)0xe9, &ps);
  if (r != 2) return 1;
  if ((unsigned char)buf[0] != 0xc3 || (unsigned char)buf[1] != 0xa9) return 2;
  /* U+20AC -> E2 82 AC */
  r = wcrtomb(buf, (wchar_t)0x20ac, &ps);
  if (r != 3) return 3;
  if ((unsigned char)buf[0] != 0xe2 || (unsigned char)buf[1] != 0x82 ||
      (unsigned char)buf[2] != 0xac) return 4;
  /* U+1F600 -> F0 9F 98 80 */
  r = wcrtomb(buf, (wchar_t)0x1f600, &ps);
  if (r != 4) return 5;
  if ((unsigned char)buf[0] != 0xf0 || (unsigned char)buf[1] != 0x9f ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 6;
  /* mrtomb on the same sequences */
  r = mbrlen("\xc3\xa9", 2, &ps);
  if (r != 2) return 7;
  r = mbrlen("\xe2\x82\xac", 3, &ps);
  if (r != 3) return 8;
  r = mbrlen("\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4) return 9;
  /* incomplete */
  r = mbrlen("\xe2\x82", 2, &ps);
  if (r != (size_t)-2) return 10;
  return 0;
}
