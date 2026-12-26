// FEATURES: libc.limits.SHRT_MIN libc.limits.SHRT_MAX libc.limits.INT_MIN libc.limits.INT_MAX libc.limits.UINT_MAX
// MODE: run
#include <limits.h>

int main(void) {
  if (SHRT_MIN != -32768) return 1;
  if (SHRT_MAX != 32767) return 2;
  if (USHRT_MAX != 65535) return 3;
  if (INT_MIN != (-2147483647 - 1)) return 4;
  if (INT_MAX != 2147483647) return 5;
  if (UINT_MAX != 4294967295U) return 6;
  /* Types agree with the macros. */
  if (sizeof(short) * CHAR_BIT != 16) return 7;
  if (sizeof(int) * CHAR_BIT != 32) return 8;
  short s = SHRT_MIN;
  if (s != -32768) return 9;
  int i = INT_MAX;
  if (i + 0 != 2147483647) return 10;
  unsigned u = UINT_MAX;
  if ((unsigned)(u + 1u) != 0) return 11;
  return 0;
}
