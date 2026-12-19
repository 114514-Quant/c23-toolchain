// FEATURES: libc.stddef.size_t libc.stddef.ptrdiff_t libc.stddef.wchar_t lang.type.int-sizes
// MODE: run
// C23 §7.21: size_t, ptrdiff_t, wchar_t on x86_64 Linux (LP64).
#include <stddef.h>

int main(void) {
  if (sizeof(size_t) != 8) return 1;
  if (sizeof(ptrdiff_t) != 8) return 2;
  if (sizeof(wchar_t) != 4) return 3;
  if (_Generic((size_t)0, unsigned long: 1, default: 0) != 1) return 4;
  if (_Generic((ptrdiff_t)0, long: 1, default: 0) != 1) return 5;
  if (_Generic((wchar_t)0, int: 1, default: 0) != 1) return 6;
  /* sizeof yields size_t; pointer subtraction yields ptrdiff_t. */
  if (_Generic(sizeof(int), size_t: 1, default: 0) != 1) return 7;
  static int a[4];
  if (_Generic(&a[0] + 3 - &a[0], ptrdiff_t: 1, default: 0) != 1) return 8;
  if ((size_t)-1 <= (size_t)0) return 9;  /* size_t is unsigned */
  if ((ptrdiff_t)-1 >= (ptrdiff_t)0) return 10; /* ptrdiff_t is signed */
  return 0;
}
