// FEATURES: libc.stdint.uint8_t libc.stdint.int64_t libc.stdint.uint32_t lang.type.unsigned-wrap
// MODE: run
// C23 6.2.5/7.22: behavior of the fixed-width types in arithmetic (wrap and
// promotion).
#include <stdint.h>

int main(void) {
  uint8_t a = 200, b = 100;
  if ((uint8_t)(a + b) != 44) return 1;      /* 300 mod 256 */
  int8_t s = -128;
  if ((int8_t)(s - 1) != 127) return 2;      /* wrap via conversion */
  uint16_t u16 = 65535;
  if ((uint16_t)(u16 + 2) != 1) return 3;
  uint32_t big = 4294967295U;
  if (big + 1U != 0) return 4;
  int64_t lo = INT64_MIN;
  if (lo != -9223372036854775807LL - 1) return 6;
  uint64_t x = 0;
  if (x - 1 != UINT64_MAX) return 7;         /* unsigned subtraction wraps */
  /* Usual promotions: uint16_t promotes to int. */
  uint16_t p = 65535, q = 2;
  if (p * q != 131070) return 8;
  return 0;
}
