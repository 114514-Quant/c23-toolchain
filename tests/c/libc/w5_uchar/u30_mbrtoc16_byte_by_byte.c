// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// mbrtoc16: a two-byte BMP character fed one byte per call
// (C23 7.30.1.1.2).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char16_t c = 0;
  if (mbrtoc16(&c, "\xc3", 1, &ps) != (size_t)-2) return 1;
  if (mbrtoc16(&c, "\xa9", 1, &ps) != 1 || c != 0xE9) return 2;
  /* the state is initial again */
  if (mbrtoc16(&c, "A", 1, &ps) != 1 || c != 0x41) return 3;
  return 0;
}
