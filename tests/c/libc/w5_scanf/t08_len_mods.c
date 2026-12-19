// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: length modifiers hh h l ll j z t */
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
int main(void) {
  signed char sc = 0;
  short h = 0;
  long l = 0;
  long long ll = 0;
  intmax_t j = 0;
  size_t z = 0;
  ptrdiff_t p = 0;
  unsigned char uc = 0;
  unsigned short uh = 0;
  unsigned long long ull = 0;
  if (sscanf("100", "%hhd", &sc) != 1 || sc != 100) return 1;
  if (sscanf("300", "%hhu", &uc) != 1 || uc != 44) return 2;
  if (sscanf("70000", "%hd", &h) != 1 || h != 4464) return 3;
  if (sscanf("70000", "%hu", &uh) != 1 || uh != 4464) return 4;
  if (sscanf("1234567890123", "%ld", &l) != 1 || l != 1234567890123L) return 5;
  if (sscanf("9223372036854775807", "%lld", &ll) != 1 || ll != 9223372036854775807LL) return 6;
  if (sscanf("-5", "%jd", &j) != 1 || j != -5) return 7;
  if (sscanf("12345678901", "%zu", &z) != 1 || z != 12345678901u) return 8;
  if (sscanf("-7", "%td", &p) != 1 || p != -7) return 9;
  if (sscanf("ffffffffffffffff", "%llx", &ull) != 1 || ull != 18446744073709551615ULL) return 10;
  return 0;
}
