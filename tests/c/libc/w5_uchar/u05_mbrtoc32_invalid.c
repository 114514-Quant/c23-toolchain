// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc32: invalid sequences give (size_t)-1 and reset the state
// (C23 7.30.1.1.4).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c = 0;
  /* lone continuation bytes cannot start a character */
  if (mbrtoc32(&c, "\x80", 1, &ps) != (size_t)-1) return 1;
  if (mbrtoc32(&c, "\xff", 1, &ps) != (size_t)-1) return 2;
  /* the state is reset after an error: a fresh conversion works */
  if (mbrtoc32(&c, "A", 1, &ps) != 1 || c != 'A') return 3;
  return 0;
}
