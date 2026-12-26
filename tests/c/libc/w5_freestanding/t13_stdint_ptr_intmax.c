// FEATURES: libc.stdint.intptr_t libc.stdint.uintptr_t libc.stdint.intmax_t libc.stdint.uintmax_t
// MODE: run
// C23 7.22.1.4-5: pointer-holding and greatest-width integer types.
#include <stdint.h>

int main(void) {
  int x;
  if (sizeof(intptr_t) != sizeof(&x)) return 1;
  if (sizeof(uintptr_t) != sizeof(&x)) return 2;
  if (sizeof(intmax_t) != 8 || sizeof(uintmax_t) != 8) return 3;
  if (_Generic((intptr_t)0, long: 1, default: 0) != 1) return 4;
  if (_Generic((uintptr_t)0, unsigned long: 1, default: 0) != 1) return 5;
  if (_Generic((intmax_t)0, long: 1, default: 0) != 1) return 6;
  if (_Generic((uintmax_t)0, unsigned long: 1, default: 1 - 1) != 1) return 7;
  /* An object pointer converts to uintptr_t and back unchanged. */
  if ((void *)(uintptr_t)&x != (void *)&x) return 8;
  return 0;
}
