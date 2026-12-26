// FEATURES: libc.stdint.intmax_t libc.stdint.INTMAX_MAX libc.stdint.UINTMAX_MAX
// MODE: run
#include <stdint.h>

int main(void) {
  if (sizeof(intmax_t) != 8) return 1;
  if (sizeof(uintmax_t) != 8) return 2;
  /* intmax_t holds every signed standard integer value. */
  if (INTMAX_MIN != (-9223372036854775807L - 1)) return 3;
  if (INTMAX_MAX != 9223372036854775807L) return 4;
  if (UINTMAX_MAX != 18446744073709551615UL) return 5;
  intmax_t a = INT64_MAX;
  if (a != INTMAX_MAX) return 6;
  uintmax_t b = UINT64_MAX;
  if (b != UINTMAX_MAX) return 7;
  /* intmax_t is long on this target. */
  if (_Generic((intmax_t)0, long: 1, default: 0) != 1) return 8;
  if (_Generic((uintmax_t)0, unsigned long: 1, default: 0) != 1) return 9;
  if ((intmax_t)(INTMAX_MIN + 1) < 0 ? 0 : 1) return 10;
  if ((uintmax_t)-1 != UINTMAX_MAX) return 11;
  return 0;
}
