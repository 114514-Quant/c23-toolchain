// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// c16rtomb: a surrogate pair encodes as one 4-byte UTF-8 character
// (C23 7.30.1.1.3).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char buf[8];
  mbstate_t ps = {0};
  /* high surrogate: nothing can be written yet */
  if (c16rtomb(buf, (char16_t)0xD83D, &ps) != 0) return 1;
  /* the matching low surrogate completes U+1F600 = F0 9F 98 80 */
  if (c16rtomb(buf, (char16_t)0xDE00, &ps) != 4) return 2;
  if ((unsigned char)buf[0] != 0xF0 || (unsigned char)buf[1] != 0x9F ||
      (unsigned char)buf[2] != 0x98 || (unsigned char)buf[3] != 0x80) return 3;
  return 0;
}
