// FEATURES: libc.stdint.intptr_t libc.stdint.UINTPTR_MAX libc.stdint.INTPTR_MAX
// MODE: run
#include <stdint.h>

int main(void) {
  if (sizeof(intptr_t) != 8) return 1;
  if (sizeof(uintptr_t) != 8) return 2;
  /* Pointer <-> integer round trips. */
  static int x = 7;
  void *p = &x;
  uintptr_t u = (uintptr_t)p;
  if ((void *)u != p) return 3;
  if (*(int *)(void *)u != 7) return 4;
  intptr_t s = (intptr_t)p;
  if ((void *)(intptr_t)p != p) return 5;
  if (s != (intptr_t)u) return 6; /* same value, same width */
  /* Limits. */
  if (INTPTR_MIN != (-9223372036854775807L - 1)) return 7;
  if (INTPTR_MAX != 9223372036854775807L) return 8;
  if (UINTPTR_MAX != 18446744073709551615UL) return 9;
  if (UINTPTR_MAX >= (uintptr_t)p ? 0 : 1) return 10; /* any object address fits */
  /* intptr_t is long on this target. */
  if (_Generic((intptr_t)0, long: 1, default: 0) != 1) return 11;
  if (_Generic((uintptr_t)0, unsigned long: 1, default: 0) != 1) return 12;
  return 0;
}
