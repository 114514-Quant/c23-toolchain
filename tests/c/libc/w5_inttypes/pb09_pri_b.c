// FEATURES: libc.inttypes.PRIb32 libc.inttypes.PRIB32
// MODE: run
// EXIT: 0
// C23 7.8.1: PRIb32/PRIB32 binary conversion (C23 new in printf).
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIb32 "\n", (uint32_t)5u);
  printf("%" PRIb32 "\n", (uint32_t)0u);
  printf("%" PRIB32 "\n", (uint32_t)4294967295u);
  printf("%" PRIb64 "\n", (uint64_t)3ull);
  return 0;
}
