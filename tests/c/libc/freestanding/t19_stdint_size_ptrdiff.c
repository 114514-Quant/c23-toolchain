// FEATURES: libc.stdint.SIZE_MAX libc.stdint.PTRDIFF_MIN libc.stdint.PTRDIFF_MAX libc.stdint.SIZE_WIDTH
// MODE: run
#include <stdint.h>
#include <stddef.h>

int main(void) {
  /* size_t / ptrdiff_t limits match the 64-bit fundamental types. */
  if (SIZE_MAX != 18446744073709551615UL) return 1;
  if (SIZE_MAX != UINT64_MAX) return 2;
  if (PTRDIFF_MIN != (-9223372036854775807L - 1)) return 3;
  if (PTRDIFF_MAX != 9223372036854775807L) return 4;
  if (PTRDIFF_MAX != INT64_MAX) return 5;
  if (SIZE_WIDTH != 64) return 6;
  if (PTRDIFF_WIDTH != 64) return 7;
  /* SIZE_MAX is the largest sizeof result. */
  if (SIZE_MAX / 2 < sizeof(struct { char c[64]; })) return 8;
  /* ptrdiff_t can express any in-bounds pointer difference. */
  static char big[257];
  if (&big[256] - &big[0] != 256) return 9;
  if ((size_t)(&big[256] - &big[0]) != 256) return 10;
  return 0;
}
