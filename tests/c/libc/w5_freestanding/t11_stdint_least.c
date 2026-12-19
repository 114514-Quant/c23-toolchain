// FEATURES: libc.stdint.int_least8_t libc.stdint.int_least64_t libc.stdint.uint_least8_t libc.stdint.int_fast8_t
// MODE: run
// C23 7.22.1.2: minimum-width integer types.
#include <stdint.h>

int main(void) {
  if (sizeof(int_least8_t) != 1 || sizeof(uint_least8_t) != 1) return 1;
  if (sizeof(int_least16_t) != 2 || sizeof(uint_least16_t) != 2) return 2;
  if (sizeof(int_least32_t) != 4 || sizeof(uint_least32_t) != 4) return 3;
  if (sizeof(int_least64_t) != 8 || sizeof(uint_least64_t) != 8) return 4;
  int_least64_t big = 9007199254740993LL;
  if (big / 3 != 3002399751580331LL) return 5;
  uint_least32_t u = 4294967295u;
  if (u + 1u != 0) return 6;
  return 0;
}
