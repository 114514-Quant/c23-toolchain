// FEATURES: libc.stdint.INT8_C libc.stdint.INT64_C libc.stdint.UINT64_C libc.stdint.INTMAX_C
// MODE: run
// C23 7.22.4 integer constant macros.
#include <stdint.h>

int main(void) {
  if (INT8_C(42) != 42 || INT16_C(42) != 42) return 1;
  if (INT32_C(42) != 42 || INT64_C(42) != 42) return 2;
  /* Types: INT8_C/INT16_C/INT32_C have the promoted type int; INT64_C is
     long, UINT64_C unsigned long on LP64. */
  if (_Generic(INT8_C(1), int: 1, default: 0) != 1) return 3;
  if (_Generic(INT64_C(1), long: 1, default: 0) != 1) return 4;
  if (_Generic(UINT32_C(1), unsigned int: 1, default: 0) != 1) return 5;
  if (_Generic(UINT64_C(1), unsigned long: 1, default: 0) != 1) return 6;
  if (INTMAX_C(42) != 42 || UINTMAX_C(42) != 42) return 7;
  if (INT64_C(9007199254740993) != 9007199254740993L) return 8;
  if (UINT64_C(18446744073709551615) != UINT64_MAX) return 9;
  return 0;
}
