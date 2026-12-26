// FEATURES: libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// ORACLE: none
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  size_t r;
  /* U+1F600 -> F0 9F 98 80 */
  r = c32rtomb(buf, (char32_t)0x1f600, &ps);
  if (r != 4) return 1;
  if ((unsigned char)buf[0] != 0xf0 || (unsigned char)buf[1] != 0x9f ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 2;
  /* U+00E9 -> C3 A9 */
  r = c32rtomb(buf, (char32_t)0xe9, &ps);
  if (r != 2) return 3;
  if ((unsigned char)buf[0] != 0xc3 || (unsigned char)buf[1] != 0xa9) return 4;
  /* U+0000 -> single null byte, state reset */
  r = c32rtomb(buf, (char32_t)0, &ps);
  if (r != 1 || buf[0] != '\0') return 5;
  /* surrogate code points are not valid UTF-32 scalars */
  r = c32rtomb(buf, (char32_t)0xd800, &ps);
  if (r != (size_t)-1) return 6;
  return 0;
}
