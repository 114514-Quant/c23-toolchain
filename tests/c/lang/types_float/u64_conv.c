// FEATURES: lang.type.float-conv
// MODE: run
// 64-bit integer <-> double conversions
#include <stdio.h>
#include <stdint.h>

int main(void) {
  uint64_t m = UINT64_MAX; /* 2^64-1 */
  double dm = (double)m;   /* rounds up to 2^64 */
  printf("%d\n", (int)(dm == 18446744073709551616.0));
  printf("%d\n", (int)(dm > 1.8e19));
  printf("%d\n", (int)(dm < 1.9e19));
  uint64_t h = 0x8000000000000000ull; /* 2^63 */
  double dh = (double)h;
  printf("%d\n", (int)(dh == 9223372036854775808.0));
  uint64_t back = (uint64_t)dh; /* in range again */
  printf("%llu\n", (unsigned long long)back);
  printf("%d\n", (int)((double)(uint64_t)1234567890123456789ull == 1234567890123456768.0));
  printf("%llu\n", (unsigned long long)(uint64_t)1.5e19);
  return 0;
}
