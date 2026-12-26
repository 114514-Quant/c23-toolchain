// FEATURES: libc.inttypes.SCNb32
// MODE: run
// EXIT: 0
// C23 7.8.1: SCNb32 binary scanf conversion (C23 new).
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  uint32_t a;
  uint64_t b;
  int n = sscanf("1010 111", "%" SCNb32 " %" SCNb64, &a, &b);
  printf("n=%d\n", n);
  printf("%" PRIu32 " %" PRIu64 "\n", a, b);
  return 0;
}
