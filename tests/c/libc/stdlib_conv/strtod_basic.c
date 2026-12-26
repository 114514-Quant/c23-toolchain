// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
static int bits(const char *s, uint64_t want) {
  double d = strtod(s, 0);
  uint64_t u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  const char *s;
  char *e;
  if (!bits("1.5", 0x3FF8000000000000ULL)) return 1;
  if (!bits("2.", 0x4000000000000000ULL)) return 2;
  if (!bits(".5", 0x3FE0000000000000ULL)) return 3;
  if (!bits("1e3", 0x408F400000000000ULL)) return 4;
  if (!bits("1E-3", 0x3F50624DD2F1A9FCULL)) return 5;
  if (!bits("+.5e0", 0x3FE0000000000000ULL)) return 6;
  if (!bits("0.00015e4", 0x3FF8000000000000ULL)) return 7;
  s = "  12.5xyz";
  if (strtod(s, &e) != 12.5 || e != s + 6) return 8;
  s = "1.5abc";
  if (strtod(s, &e) != 1.5 || e != s + 3) return 9;
  return 0;
}
