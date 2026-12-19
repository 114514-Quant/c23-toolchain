// FEATURES: libc.stdlib.atof
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static int bits(const char *s, uint64_t want) {
  double d = atof(s);
  uint64_t u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  if (!bits("2.5e2", 0x406F400000000000ULL)) return 1;
  if (!bits("1e23", 0x44B52D02C7E14AF6ULL)) return 2;
  if (!bits("0.1", 0x3FB999999999999AULL)) return 3;
  if (!bits("3.25", 0x400A000000000000ULL)) return 4;
  if (!bits("-1.5", 0xBFF8000000000000ULL)) return 5;
  return 0;
}
