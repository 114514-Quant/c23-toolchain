// FEATURES: libc.stddef.size_t libc.stddef.ptrdiff_t lang.type.int-sizes lang.expr.sizeof
// MODE: run
#include <stddef.h>
#include <stdint.h>

int main(void) {
  if (sizeof(size_t) != 8) return 1;
  if (sizeof(ptrdiff_t) != 8) return 2;
  /* size_t is unsigned long, ptrdiff_t is long on this target. */
  if (_Generic((size_t)0, unsigned long: 1, default: 0) != 1) return 3;
  if (_Generic((ptrdiff_t)0, long: 1, default: 0) != 1) return 4;
  /* sizeof yields size_t. */
  if (_Generic(sizeof(int), size_t: 1, default: 0) != 1) return 5;
  /* Pointer subtraction yields ptrdiff_t. */
  static int a[4];
  if (_Generic(&a[3] - &a[0], ptrdiff_t: 1, default: 0) != 1) return 6;
  if ((size_t)-1 > (size_t)0 == 0) return 7; /* size_t is unsigned */
  return 0;
}
