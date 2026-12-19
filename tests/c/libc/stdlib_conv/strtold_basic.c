// FEATURES: libc.stdlib.strtold libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <string.h>
#include <errno.h>
/* x87 80-bit extended: compare the 10 significant bytes via memcpy */
static int bits10(const char *s, const unsigned char *want, int want_range) {
  long double d;
  unsigned char b[10];
  errno = 0;
  d = strtold(s, 0);
  memcpy(b, &d, 10);
  return memcmp(b, want, 10) == 0 && (errno == ERANGE) == want_range;
}
int main(void) {
  static const unsigned char b01[10] = {0xCD,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xFB,0x3F};
  static const unsigned char b15[10] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xC0,0xFF,0x3F};
  static const unsigned char b20[10] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x40};
  static const unsigned char b05[10] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xFE,0x3F};
  static const unsigned char b4000[10] = {0x61,0x8C,0x55,0xFE,0x23,0x83,0xBA,0xD1,0xE6,0x73};
  static const unsigned char binf[10] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xFF,0x7F};
  static const unsigned char bzero[10] = {0,0,0,0,0,0,0,0,0,0};
  if (!bits10("0.1", b01, 0)) return 1;
  if (!bits10("1.5", b15, 0)) return 2;
  if (!bits10("2", b20, 0)) return 3;
  if (!bits10("0.5", b05, 0)) return 4;
  if (!bits10("1e4000", b4000, 0)) return 5;
  if (!bits10("1e4933", binf, 1)) return 6;   /* -> inf */
  if (!bits10("1e-5000", bzero, 1)) return 7; /* -> 0 */
  if (strtold("nan", 0) == strtold("nan", 0)) return 8;
  return 0;
}
