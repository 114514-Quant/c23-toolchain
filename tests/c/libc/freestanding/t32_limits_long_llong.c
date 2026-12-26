// FEATURES: libc.limits.LONG_MIN libc.limits.LONG_MAX libc.limits.LLONG_MIN libc.limits.ULLONG_MAX lang.type.int-sizes
// MODE: run
#include <limits.h>

int main(void) {
  if (LONG_MIN != (-9223372036854775807L - 1)) return 1;
  if (LONG_MAX != 9223372036854775807L) return 2;
  if (ULONG_MAX != 18446744073709551615UL) return 3;
  if (LLONG_MIN != (-9223372036854775807LL - 1)) return 4;
  if (LLONG_MAX != 9223372036854775807LL) return 5;
  if (ULLONG_MAX != 18446744073709551615ULL) return 6;
  /* long and long long are both 64 bits on this target. */
  if (sizeof(long) != 8) return 7;
  if (sizeof(long long) != 8) return 8;
  if (LONG_MAX != LLONG_MAX) return 9;
  if (ULONG_MAX != ULLONG_MAX) return 10;
  long l = LONG_MIN;
  if (l != -9223372036854775807L - 1) return 11;
  unsigned long ul = ULONG_MAX;
  if ((unsigned long)(ul + 1UL) != 0) return 12;
  return 0;
}
