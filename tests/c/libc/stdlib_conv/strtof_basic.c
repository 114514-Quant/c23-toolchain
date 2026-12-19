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
  if (!bits("1.5", 0x3FC00000u, 0)) return 1;
  if (!bits("0.5", 0x3F000000u, 0)) return 2;
  if (!bits("16777217", 0x4B800000u, 0)) return 3;  /* 2^24+1 -> 2^24 */
  if (!bits("16777219", 0x4B800002u, 0)) return 4;  /* 2^24+3 -> 2^24+2 */
  if (!bits("33554431", 0x4C000000u, 0)) return 5;  /* 2^25-1 -> 2^25 */
  if (!bits("33554433", 0x4C000000u, 0)) return 6;  /* 2^25+1 -> 2^25 */
  if (!bits("1.0000001", 0x3F800001u, 0)) return 7;
  if (!bits("1.000000059604644775390625", 0x3F800000u, 0)) return 8; /* exact tie -> 1.0 */
  if (!bits("3.4028235e38", 0x7F7FFFFFu, 0)) return 9; /* FLT_MAX */
  if (!bits("3.5e38", 0x7F800000u, 1)) return 10;       /* -> inf */
  if (!bits("1e40", 0x7F800000u, 1)) return 11;
  return 0;
}
