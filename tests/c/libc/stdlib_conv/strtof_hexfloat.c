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
  if (!bits("0x1p0", 0x3F800000u, 0)) return 1;
  if (!bits("0x1.8p0", 0x3FC00000u, 0)) return 2;
  if (!bits("0x1p-1", 0x3F000000u, 0)) return 3;
  if (!bits("0x1p128", 0x7F800000u, 1)) return 4; /* -> inf */
  return 0;
}
