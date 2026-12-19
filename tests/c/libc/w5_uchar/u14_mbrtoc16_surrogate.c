// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// mbrtoc16: an astral character yields a UTF-16 surrogate pair; the low
// surrogate comes from a follow-up call returning (size_t)-3
// (C23 7.30.1.1.2).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char16_t c = 0;
  size_t r;
  /* U+1F600 = F0 9F 9A 80 -> D83D DE00 */
  r = mbrtoc16(&c, "\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4) return 1;
  if (c != 0xD83D) return 2;
  /* the follow-up call consumes no input and returns (size_t)-3 */
  r = mbrtoc16(&c, "", 0, &ps);
  if (r != (size_t)-3) return 3;
  if (c != 0xDE00) return 4;
  /* the state is initial again */
  if (mbrtoc16(&c, "A", 1, &ps) != 1 || c != 0x41) return 5;
  return 0;
}
