// FEATURES: libc.limits.SCHAR_MIN libc.limits.INT_MAX libc.limits.LONG_MAX libc.limits.UCHAR_MAX
// MODE: run
// C23 5.2.4.2.1: limits of integer types (x86_64, char signed).
#include <limits.h>

int main(void) {
  if (CHAR_BIT != 8) return 1;
  if (SCHAR_MIN != -128 || SCHAR_MAX != 127) return 2;
  if (UCHAR_MAX != 255) return 3;
  if (CHAR_MIN != SCHAR_MIN || CHAR_MAX != SCHAR_MAX) return 4; /* char signed */
  if (SHRT_MIN != -32768 || SHRT_MAX != 32767) return 5;
  if (USHRT_MAX != 65535) return 6;
  if (INT_MIN != (-2147483647 - 1) || INT_MAX != 2147483647) return 7;
  if (UINT_MAX != 4294967295U) return 8;
  if (LONG_MIN != (-9223372036854775807L - 1) || LONG_MAX != 9223372036854775807L) return 9;
  if (ULONG_MAX != 18446744073709551615UL) return 10;
  if (LLONG_MIN != (-9223372036854775807LL - 1) || LLONG_MAX != 9223372036854775807LL) return 11;
  if (ULLONG_MAX != 18446744073709551615ULL) return 12;
  return 0;
}
