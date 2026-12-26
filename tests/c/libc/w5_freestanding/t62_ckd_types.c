// FEATURES: libc.stdckdint.ckd_add libc.stdckdint.ckd_sub libc.stdckdint.ckd_mul
// MODE: run
// C23 7.20.1: ckd_* with narrow/wide result types
#include <stdio.h>
#include <stdckdint.h>
#include <stdint.h>

static int evals = 0;
static int bump(int v) { evals++; return v; }

int main(void) {
  /* Narrow result types. */
  int8_t r8;
  int o1 = ckd_add(&r8, 100, 100);        /* 200 does not fit in int8 */
  printf("i8: %d ovf=%d\n", r8, o1);
  uint8_t ru8;
  int o2 = ckd_add(&ru8, 250, 10);        /* 260 mod 256 = 4 */
  printf("u8: %u ovf=%d\n", ru8, o2);
  int16_t r16;
  int o3 = ckd_mul(&r16, 300, 300);       /* 90000 > INT16_MAX */
  printf("i16: %d ovf=%d\n", r16, o3);
  /* Signed/unsigned argument mixes. */
  int64_t r64;
  int o4 = ckd_mul(&r64, -3, 5u);
  printf("i64: %lld ovf=%d\n", (long long)r64, o4);
  /* Single evaluation of each argument. */
  int r;
  evals = 0;
  ckd_add(&r, bump(21), bump(21));
  printf("evals=%d r=%d\n", evals, r);
  /* Chained use in a loop: detect wrap of a counter. */
  unsigned u = UINT32_MAX - 1;
  int wrapped = 0;
  for (int i = 0; i < 5; i++) {
    if (ckd_add(&u, u, 1u)) wrapped++;
  }
  printf("wrapped=%d u=%u\n", wrapped, u);
  return 0;
}
