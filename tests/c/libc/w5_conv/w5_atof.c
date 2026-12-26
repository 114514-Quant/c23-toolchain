// FEATURES: libc.stdlib.atof
// EXIT: 0
/* C23 7.24.1: atof is equivalent to strtod(nptr, NULL). */
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int bits(double d, unsigned long long want) {
  unsigned long long u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  if (atof("2.5e2") != 250.0) return 1;
  if (atof("  -1.5") != -1.5) return 2;
  if (!bits(atof("0.1"), 0x3FB999999999999AULL)) return 3;
  if (!bits(atof("1e23"), 0x44B52D02C7E14AF6ULL)) return 4;
  if (!isinf(atof("inf"))) return 5;
  if (atof("0x1p4") != 16.0) return 6; /* C23 hex float */
  if (atof("junk") != 0.0) return 7;
  return 0;
}
