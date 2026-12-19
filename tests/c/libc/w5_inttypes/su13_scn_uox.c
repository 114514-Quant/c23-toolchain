// FEATURES: libc.inttypes.SCNu8 libc.inttypes.SCNu32 libc.inttypes.SCNu64 libc.inttypes.SCNo32 libc.inttypes.SCNo64 libc.inttypes.SCNx32 libc.inttypes.SCNx64
// MODE: run
// EXIT: 0
// C23 7.8.1: SCNu/SCNo/SCNx unsigned conversions.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  uint8_t a;
  uint32_t b;
  uint64_t c;
  uint32_t d;
  uint64_t e;
  uint32_t f;
  uint64_t g;
  int n = sscanf("255 42 18446744073709551615 52 100 1f ff",
                 "%" SCNu8 " %" SCNu32 " %" SCNu64 " %" SCNo32 " %" SCNo64
                 " %" SCNx32 " %" SCNx64, &a, &b, &c, &d, &e, &f, &g);
  printf("n=%d\n", n);
  printf("%" PRIu8 " %" PRIu32 " %" PRIu64 "\n", a, b, c);
  printf("%" PRIu32 " %" PRIu64 "\n", d, e);
  printf("%" PRIx32 " %" PRIx64 "\n", f, g);
  return 0;
}
