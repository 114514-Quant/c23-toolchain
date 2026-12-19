// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// ORACLE: none
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  size_t r;

  /* ASCII unit */
  r = c16rtomb(buf, 0x41, &ps);
  if (r != 1 || buf[0] != 'A') return 1;

  /* null wide character resets the state */
  r = c16rtomb(buf, 0, &ps);
  if (r != 1 || buf[0] != '\0') return 2;

  /* BMP character U+20AC -> E2 82 AC */
  r = c16rtomb(buf, 0x20ac, &ps);
  if (r != 3) return 3;
  if ((unsigned char)buf[0] != 0xe2 || (unsigned char)buf[1] != 0x82 ||
      (unsigned char)buf[2] != 0xac) return 4;

  /* surrogate pair: high surrogate alone stores nothing (C23: returns 0) */
  r = c16rtomb(buf, 0xd83d, &ps);
  if (r != 0) return 5;
  /* low surrogate completes the pair: 4 bytes F0 9F 98 80 */
  r = c16rtomb(buf, 0xde00, &ps);
  if (r != 4) return 6;
  if ((unsigned char)buf[0] != 0xf0 || (unsigned char)buf[1] != 0x9f ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 7;

  /* a lone low surrogate is an encoding error */
  r = c16rtomb(buf, 0xde00, &ps);
  if (r != (size_t)-1) return 8;
  return 0;
}
