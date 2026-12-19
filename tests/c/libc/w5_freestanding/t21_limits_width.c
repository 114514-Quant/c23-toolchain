// FEATURES: libc.limits.INT_WIDTH libc.limits.CHAR_WIDTH libc.limits.LONG_WIDTH libc.limits.BOOL_WIDTH
// MODE: run
// C23 5.2.4.2.1a: *_WIDTH macros of <limits.h> (C23).
#include <limits.h>

int main(void) {
  if (BOOL_WIDTH != 1) return 1;
  if (CHAR_WIDTH != 8) return 2;
  if (SCHAR_WIDTH != 8 || UCHAR_WIDTH != 8) return 3;
  if (SHRT_WIDTH != 16 || USHRT_WIDTH != 16) return 4;
  if (INT_WIDTH != 32 || UINT_WIDTH != 32) return 5;
  if (LONG_WIDTH != 64 || ULONG_WIDTH != 64) return 6;
  if (LLONG_WIDTH != 64 || ULLONG_WIDTH != 64) return 7;
  /* Consistency: the top bit of the max value sits at WIDTH-1. */
  unsigned int u = UINT_MAX;
  if (u >> (INT_WIDTH - 1) != 1u) return 8;
  unsigned long ul = ULONG_MAX;
  if (ul >> (LONG_WIDTH - 1) != 1ul) return 9;
  return 0;
}
