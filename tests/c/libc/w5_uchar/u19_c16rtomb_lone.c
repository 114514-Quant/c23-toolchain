// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// c16rtomb: a lone low surrogate is an encoding error (C23 7.30.1.1.3).
#include <locale.h>
#include <errno.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char buf[8];
  mbstate_t ps = {0};
  errno = 0;
  if (c16rtomb(buf, (char16_t)0xDE00, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  /* a lone high surrogate followed by a different low surrogate still
   * forms a valid pair (U+1F601): 4 bytes, not an error */
  if (c16rtomb(buf, (char16_t)0xD83D, &ps) != 0) return 3;
  if (c16rtomb(buf, (char16_t)0xDE01, &ps) != 4) return 4;
  if ((unsigned char)buf[0] != 0xF0 || (unsigned char)buf[1] != 0x9F ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x81) return 5;
  return 0;
}
