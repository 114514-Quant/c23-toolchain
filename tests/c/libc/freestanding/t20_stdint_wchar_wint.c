// FEATURES: libc.stdint.WCHAR_MIN libc.stdint.WCHAR_MAX libc.stdint.WINT_MIN libc.stdint.WINT_MAX
// MODE: run
#include <stdint.h>
#include <stddef.h>

int main(void) {
  /* wchar_t is a 32-bit signed int on this target. */
  if (WCHAR_MIN != (-2147483647 - 1)) return 1;
  if (WCHAR_MAX != 2147483647) return 2;
  if (WCHAR_WIDTH != 32) return 3;
  if ((wchar_t)WCHAR_MIN != WCHAR_MIN) return 4;
  if ((wchar_t)WCHAR_MAX != WCHAR_MAX) return 5;
  /* wint_t is a 32-bit unsigned int on this target. */
  if (WINT_MIN != 0U) return 6;
  if (WINT_MAX != 4294967295U) return 7;
  if (WINT_WIDTH != 32) return 8;
  if ((uint32_t)WINT_MAX != UINT32_MAX) return 9;
  /* L'z' fits and round-trips through wchar_t. */
  wchar_t w = L'z';
  if (w != 122) return 10;
  return 0;
}
