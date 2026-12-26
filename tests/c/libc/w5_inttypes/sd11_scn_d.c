// FEATURES: libc.inttypes.SCNd8 libc.inttypes.SCNd16 libc.inttypes.SCNd32 libc.inttypes.SCNd64
// MODE: run
// EXIT: 0
// C23 7.8.1: SCNd* with sscanf on exact-width signed types.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  int8_t a;
  int16_t b;
  int32_t c;
  int64_t d;
  int n = sscanf("-128 32767 -2147483648 -9223372036854775808",
                 "%" SCNd8 " %" SCNd16 " %" SCNd32 " %" SCNd64, &a, &b, &c, &d);
  printf("n=%d\n", n);
  printf("%" PRId8 " %" PRId16 " %" PRId32 " %" PRId64 "\n", a, b, c, d);
  return 0;
}
