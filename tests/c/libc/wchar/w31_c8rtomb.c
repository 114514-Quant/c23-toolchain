// FEATURES: libc.uchar.c8rtomb
// MODE: run
// EXIT: 0
// ORACLE: none
// c8rtomb: char8_t (UTF-8 code unit) -> narrow multibyte (also UTF-8), C23 7.30.1.2.
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[16];
  size_t r;
  /* ASCII unit passes through */
  r = c8rtomb(buf, (char8_t)'A', &ps);
  if (r != 1 || buf[0] != 'A') return 1;
  /* null character resets the state */
  r = c8rtomb(buf, (char8_t)0, &ps);
  if (r != 1 || buf[0] != '\0') return 2;
  /* a lone continuation byte is an encoding error */
  r = c8rtomb(buf, (char8_t)0x80, &ps);
  if (r != (size_t)-1) return 3;
  /* a lead byte alone is not a complete character: nothing stored */
  r = c8rtomb(buf, (char8_t)0xc3, &ps);
  if (r != 0) return 4;
  /* the continuation completes it: C3 A9 */
  r = c8rtomb(buf, (char8_t)0xa9, &ps);
  if (r != 2) return 5;
  if ((unsigned char)buf[0] != 0xc3 || (unsigned char)buf[1] != 0xa9) return 6;
  return 0;
}
