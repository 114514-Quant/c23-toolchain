// FEATURES: libc.stdlib.strtod libc.stdlib.strtof
// EXIT: 0
/* Correctly-rounded conversion, ties to even (C23 7.24.1.8p9, IEEE 754
 * roundTiesToEven). */
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int bits(double d, uint64_t want) {
  uint64_t u;
  memcpy(&u, &d, 8);
  return u == want;
}
static int bitsf(float f, uint32_t want) {
  uint32_t u;
  memcpy(&u, &f, 4);
  return u == want;
}
int main(void) {
  /* 2^53+1 is a tie between 2^53 and 2^53+2: rounds to even */
  if (strtod("9007199254740993", 0) != 9007199254740992.0) return 1;
  /* 2^53+3 is a tie between 2^53+2 and 2^53+4: rounds to even */
  if (strtod("9007199254740995", 0) != 9007199254740996.0) return 2;
  /* float ties at 2^24 */
  if (strtof("16777217", 0) != 16777216.0f) return 3;
  if (strtof("16777219", 0) != 16777220.0f) return 4;
  /* hard decimal case */
  if (!bits(strtod("1e23", 0), 0x44B52D02C7E14AF6ULL)) return 5;
  /* FLT_MAX from a decimal string slightly above it */
  if (strtof("3.4028235e38", 0) != FLT_MAX) return 6; /* 3.4028235e38 < halfway -> FLT_MAX, not inf */
  if (strtof("3.4028234663852886e38", 0) != FLT_MAX) return 7;
  /* hex tie: 1 + 2^-54 is a tie between 1.0 and 1+2^-52 */
  if (!bits(strtod("0x1.0000000000000008p0", 0), 0x3FF0000000000000ULL)) return 8;
  /* 1 + 2^-52 is the next double after 1.0 */
  if (!bits(strtod("0x1.0000000000001p0", 0), 0x3FF0000000000001ULL)) return 9;
  return 0;
}
