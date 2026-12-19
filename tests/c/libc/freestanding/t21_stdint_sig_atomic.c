// FEATURES: libc.stdint.SIG_ATOMIC_MIN libc.stdint.SIG_ATOMIC_MAX libc.stdint.INT32_WIDTH
// MODE: run
#include <stdint.h>

int main(void) {
  /* sig_atomic_t is int on this target. */
  if (SIG_ATOMIC_MIN != (-2147483647 - 1)) return 1;
  if (SIG_ATOMIC_MAX != 2147483647) return 2;
  if (SIG_ATOMIC_WIDTH != 32) return 3;
  if (SIG_ATOMIC_MIN != INT32_MIN) return 4;
  if (SIG_ATOMIC_MAX != INT32_MAX) return 5;
  /* The range is representable in an int. */
  int lo = SIG_ATOMIC_MIN;
  int hi = SIG_ATOMIC_MAX;
  if (lo >= hi) return 6;
  if (hi - 1 != 2147483646) return 7;
  return 0;
}
