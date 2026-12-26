// FEATURES: libc.stdckdint.ckd_sub libc.stdckdint.ckd_mul
// MODE: run
// C23 7.20.1: ckd_sub
#include <stdio.h>
#include <stdckdint.h>
#include <stdint.h>

int main(void) {
  int r;
  int o1 = ckd_sub(&r, 10, 4);
  printf("ckd_sub(10,4)=%d ovf=%d\n", r, o1);
  int o2 = ckd_sub(&r, INT32_MIN, 1);
  printf("ckd_sub(INT32_MIN,1)=%d ovf=%d\n", r, o2);
  unsigned int ur;
  int o3 = ckd_sub(&ur, 0u, 1u);
  printf("ckd_sub(0,1)=%u ovf=%d\n", ur, o3);
  long long rl;
  int o4 = ckd_sub(&rl, INT32_MIN, 1);
  printf("ckd_sub_wide(INT32_MIN,1)=%lld ovf=%d\n", rl, o4);
  int m1 = ckd_mul(&r, 6, 7);
  printf("ckd_mul(6,7)=%d ovf=%d\n", r, m1);
  int m2 = ckd_mul(&r, INT32_MAX, 2);
  printf("ckd_mul(INT32_MAX,2)=%d ovf=%d\n", r, m2);
  long long rm;
  int m3 = ckd_mul(&rm, INT32_MAX, 2);
  printf("ckd_mul_wide(INT32_MAX,2)=%lld ovf=%d\n", rm, m3);
  return 0;
}
