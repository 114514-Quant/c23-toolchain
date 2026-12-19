// FEATURES: libc.stdint.PTRDIFF_MIN libc.stdint.SIZE_MAX libc.stdint.WCHAR_MAX libc.stdint.WINT_MAX
// MODE: run
// C23 7.22.2.5: limits of other integer types.
#include <stddef.h>
#include <stdint.h>

int main(void) {
  if (PTRDIFF_MIN != INT64_MIN || PTRDIFF_MAX != INT64_MAX) return 1;
  if (SIZE_MAX != UINT64_MAX) return 2;
  if (SIG_ATOMIC_MIN != INT32_MIN || SIG_ATOMIC_MAX != INT32_MAX) return 3;
  if (WCHAR_MIN != INT32_MIN || WCHAR_MAX != INT32_MAX) return 4;
  if (WINT_MIN != 0U || WINT_MAX != UINT32_MAX) return 5;
  /* SIZE_MAX is the max of size_t. */
  size_t m = (size_t)-1;
  if (m != SIZE_MAX) return 6;
  return 0;
}
