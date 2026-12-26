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
  if (!bits("1.5e3", 0x4097700000000000ULL)) return 1;
  if (!bits("15e2", 0x4097700000000000ULL)) return 2;
  if (!bits("150e1", 0x4097700000000000ULL)) return 3;
  if (!bits(".0015e6", 0x4097700000000000ULL)) return 4;
  if (!bits("0", 0x0000000000000000ULL)) return 5;
  if (!bits("0e0", 0x0000000000000000ULL)) return 6;
  if (!bits("-0", 0x8000000000000000ULL)) return 7;
  if (!bits("-0.0", 0x8000000000000000ULL)) return 8;
  return 0;
}
