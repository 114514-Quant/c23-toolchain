// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  signed char sc = 0;
  unsigned char uc = 0;
  short h = 0;
  unsigned short uh = 0;
  long l = 0;
  unsigned long ul = 0;
  long long ll = 0;
  unsigned long long ull = 0;
  if (sscanf("120", "%hhd", &sc) != 1 || sc != 120) return 1;
  if (sscanf("200", "%hhu", &uc) != 1 || uc != 200) return 2;
  if (sscanf("-1", "%hhd", &sc) != 1 || sc != -1) return 3;
  if (sscanf("-3200", "%hd", &h) != 1 || h != -3200) return 4;
  if (sscanf("65000", "%hu", &uh) != 1 || uh != 65000) return 5;
  if (sscanf("-123456789", "%ld", &l) != 1 || l != -123456789L) return 6;
  if (sscanf("4000000000", "%lu", &ul) != 1 || ul != 4000000000ul) return 7;
  if (sscanf("-9007199254740993", "%lld", &ll) != 1 || ll != -9007199254740993ll) return 8;
  if (sscanf("18446744073709551615", "%llu", &ull) != 1 || ull != 18446744073709551615ull) return 9;
  /* length modifiers with %i and %x */
  if (sscanf("0x7fffffffffffffff", "%li", &l) != 1 || l != 9223372036854775807L) return 10;
  if (sscanf("ffffffff", "%lx", &ul) != 1 || ul != 4294967295ul) return 11;
  return 0;
}
