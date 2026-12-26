// FEATURES: libc.stdlib.strtof libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
static int bits(const char *s, uint32_t want, int want_range) {
  uint32_t u;
  float f;
  errno = 0;
  f = strtof(s, 0);
  memcpy(&u, &f, 4);
  return u == want && (errno == ERANGE) == want_range;
}
int main(void) {
  if (!bits("1.1754943508222875e-38", 0x00800000u, 0)) return 1; /* FLT_MIN, exact */
  if (!bits("1e-45", 0x00000001u, 1)) return 2;  /* -> FLT_TRUE_MIN, inexact */
  if (!bits("2e-45", 0x00000001u, 1)) return 3;
  if (!bits("1e-46", 0x00000000u, 1)) return 4;  /* -> 0, inexact */
  if (!bits("1e-40", 0x000116C2u, 1)) return 5;
  if (!bits("1e-149", 0x00000000u, 1)) return 6;
  if (!bits("0x1p-149", 0x00000001u, 0)) return 7;  /* exact subnormal */
  if (!bits("0x1p-150", 0x00000000u, 1)) return 8;  /* tie -> 0, inexact */
  if (!bits("0x1p-127", 0x00400000u, 0)) return 9;
  return 0;
}
