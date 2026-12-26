/* C23 wN length modifiers with unsigned conversions. ORACLE: none (glibc 2.34 predates wN).
 * Expected values follow C23 7.21.6.1: wN takes an unsigned integer of exactly N bits
 * for u/o/x/X/b. */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[128];
  int r;
  r = snprintf(b, sizeof b, "%w8u", (unsigned char)255);
  if (r != 3 || !eq(b, "255")) return 1;
  r = snprintf(b, sizeof b, "%w8x", (unsigned char)255);
  if (r != 2 || !eq(b, "ff")) return 2;
  r = snprintf(b, sizeof b, "%w16u", (unsigned short)65535);
  if (r != 5 || !eq(b, "65535")) return 3;
  r = snprintf(b, sizeof b, "%w16x", (unsigned short)0x1234);
  if (r != 4 || !eq(b, "1234")) return 4;
  r = snprintf(b, sizeof b, "%w32u", 4294967295u);
  if (r != 10 || !eq(b, "4294967295")) return 5;
  r = snprintf(b, sizeof b, "%w32x", 0xdeadbeefu);
  if (r != 8 || !eq(b, "deadbeef")) return 6;
  r = snprintf(b, sizeof b, "%w64u", 18446744073709551615ull);
  if (r != 20 || !eq(b, "18446744073709551615")) return 7;
  r = snprintf(b, sizeof b, "%w64x", 18446744073709551615ull);
  if (r != 16 || !eq(b, "ffffffffffffffff")) return 8;
  r = snprintf(b, sizeof b, "%w8o", (unsigned char)255);
  if (r != 3 || !eq(b, "377")) return 9;
  r = snprintf(b, sizeof b, "%w64o", 255ull);
  if (r != 3 || !eq(b, "377")) return 10;
  return 0;
}
