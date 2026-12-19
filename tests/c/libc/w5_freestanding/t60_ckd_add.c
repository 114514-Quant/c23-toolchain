// FEATURES: libc.stdckdint.ckd_add
// MODE: run
// C23 7.20.1: ckd_add
#include <stdio.h>
#include <stdckdint.h>
#include <stdint.h>

int main(void) {
  int r;
  /* Exact results. */
  int o1 = ckd_add(&r, 2, 3);
  printf("ckd_add(2,3)=%d ovf=%d\n", r, o1);
  int o2 = ckd_add(&r, -5, 5);
  printf("ckd_add(-5,5)=%d ovf=%d\n", r, o2);
  /* Overflow: INT_MAX + 1 wraps in int. */
  int ov = ckd_add(&r, INT32_MAX, 1);
  printf("ckd_add(INT32_MAX,1)=%d ovf=%d\n", r, ov);
  /* Overflow in int is exact in a wider type. */
  long long rl;
  int ov2 = ckd_add(&rl, INT32_MAX, 1);
  printf("ckd_add_wide(INT32_MAX,1)=%lld ovf=%d\n", rl, ov2);
  /* Unsigned wrap. */
  unsigned int ur;
  int ov3 = ckd_add(&ur, UINT32_MAX, 1u);
  printf("ckd_add(UINT32_MAX,1)=%u ovf=%d\n", ur, ov3);
  return 0;
}
