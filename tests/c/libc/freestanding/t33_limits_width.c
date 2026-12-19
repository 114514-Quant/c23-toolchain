// FEATURES: libc.limits.BOOL_WIDTH libc.limits.INT_WIDTH libc.limits.LONG_WIDTH libc.limits.LLONG_WIDTH
// MODE: run
#include <limits.h>

int main(void) {
  if (BOOL_WIDTH != 1) return 1;
  if (CHAR_WIDTH != 8) return 2;
  if (SCHAR_WIDTH != 8) return 3;
  if (UCHAR_WIDTH != 8) return 4;
  if (SHRT_WIDTH != 16) return 5;
  if (USHRT_WIDTH != 16) return 6;
  if (INT_WIDTH != 32) return 7;
  if (UINT_WIDTH != 32) return 8;
  if (LONG_WIDTH != 64) return 9;
  if (ULONG_WIDTH != 64) return 10;
  if (LLONG_WIDTH != 64) return 11;
  if (ULLONG_WIDTH != 64) return 12;
  /* Widths match the type sizes (bool is 1 byte of storage, 1 value bit). */
  if (INT_WIDTH != sizeof(int) * CHAR_BIT) return 13;
  if (LONG_WIDTH != sizeof(long) * CHAR_BIT) return 14;
  if (sizeof(_Bool) != 1 || BOOL_WIDTH != 1) return 15;
  /* Widths are usable in constant expressions. */
  static int a[INT_WIDTH / 32];
  if (sizeof(a) / sizeof(a[0]) != 1) return 16;
  return 0;
}
