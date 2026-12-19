/* C23 %b and %B binary conversions. ORACLE: none (glibc 2.34 predates %b).
 * Expected values follow C23 7.21.6.1: b converts unsigned to base-2 like %o;
 * # prefixes 0b (b) / 0B (B) for nonzero values; digits are 0 and 1. */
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
  r = snprintf(b, sizeof b, "%b", 5u);
  if (r != 3 || !eq(b, "101")) return 1;
  r = snprintf(b, sizeof b, "%b", 0u);
  if (r != 1 || !eq(b, "0")) return 2;
  r = snprintf(b, sizeof b, "%b", 1u);
  if (r != 1 || !eq(b, "1")) return 3;
  r = snprintf(b, sizeof b, "%b", 255u);
  if (r != 8 || !eq(b, "11111111")) return 4;
  r = snprintf(b, sizeof b, "%b", 0xffffffffu);
  if (r != 32 || !eq(b, "11111111111111111111111111111111")) return 5;
  r = snprintf(b, sizeof b, "%#b", 5u);
  if (r != 5 || !eq(b, "0b101")) return 6;
  r = snprintf(b, sizeof b, "%#b", 0u);
  if (r != 1 || !eq(b, "0")) return 7;
  r = snprintf(b, sizeof b, "%B", 5u);
  if (r != 3 || !eq(b, "101")) return 8;
  r = snprintf(b, sizeof b, "%#B", 5u);
  if (r != 5 || !eq(b, "0B101")) return 9;
  r = snprintf(b, sizeof b, "%08b", 5u);
  if (r != 8 || !eq(b, "00000101")) return 10;
  r = snprintf(b, sizeof b, "%hhb", 0xff);
  if (r != 8 || !eq(b, "11111111")) return 11;
  r = snprintf(b, sizeof b, "%lb", 5ul);
  if (r != 3 || !eq(b, "101")) return 12;
  r = snprintf(b, sizeof b, "%llb", 0xffffffffffffffffull);
  if (r != 64 || !eq(b, "1111111111111111111111111111111111111111111111111111111111111111")) return 13;
  return 0;
}
