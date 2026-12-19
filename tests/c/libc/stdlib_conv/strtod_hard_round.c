// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static int bits(const char *s, uint64_t want) {
  double d = strtod(s, 0);
  uint64_t u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  /* correctly-rounded hard cases (round-to-nearest-even) */
  if (!bits("1e23", 0x44B52D02C7E14AF6ULL)) return 1;
  if (!bits("9007199254740993", 0x4340000000000000ULL)) return 2;   /* 2^53+1 -> 2^53 */
  if (!bits("9007199254740995", 0x4340000000000002ULL)) return 3;   /* 2^53+3 -> 2^53+2 */
  if (!bits("1.0000000000000001", 0x3FF0000000000000ULL)) return 4; /* tie -> 1.0 */
  if (!bits("0.1", 0x3FB999999999999AULL)) return 5;
  if (!bits("0.2", 0x3FC999999999999AULL)) return 6;
  if (!bits("1e1", 0x4024000000000000ULL)) return 7;
  if (!bits("1e308", 0x7FE1CCF385EBC8A0ULL)) return 8;
  if (!bits("1e-307", 0x0031FA182C40C60DULL)) return 9;
  return 0;
}
