/* C23 wN length modifiers with signed conversions. ORACLE: none (glibc 2.34 predates wN).
 * Expected values follow C23 7.21.6.1: wN takes an integer of exactly N bits
 * (signed for d/i, promoted through int in varargs). */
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
  r = snprintf(b, sizeof b, "%w8d", (signed char)-128);
  if (r != 4 || !eq(b, "-128")) return 1;
  r = snprintf(b, sizeof b, "%w8d", (signed char)127);
  if (r != 3 || !eq(b, "127")) return 2;
  r = snprintf(b, sizeof b, "%w8i", (signed char)-1);
  if (r != 2 || !eq(b, "-1")) return 3;
  r = snprintf(b, sizeof b, "%w16d", (short)-32768);
  if (r != 6 || !eq(b, "-32768")) return 4;
  r = snprintf(b, sizeof b, "%w16d", (short)32767);
  if (r != 5 || !eq(b, "32767")) return 5;
  r = snprintf(b, sizeof b, "%w32d", -2147483647 - 1);
  if (r != 11 || !eq(b, "-2147483648")) return 6;
  r = snprintf(b, sizeof b, "%w32d", 2147483647);
  if (r != 10 || !eq(b, "2147483647")) return 7;
  r = snprintf(b, sizeof b, "%w64d", -9223372036854775807LL - 1);
  if (r != 20 || !eq(b, "-9223372036854775808")) return 8;
  r = snprintf(b, sizeof b, "%w64d", 9223372036854775807LL);
  if (r != 19 || !eq(b, "9223372036854775807")) return 9;
  r = snprintf(b, sizeof b, "%w32d %w16d %w8d", 0, 0, 0);
  if (r != 5 || !eq(b, "0 0 0")) return 10;
  return 0;
}
