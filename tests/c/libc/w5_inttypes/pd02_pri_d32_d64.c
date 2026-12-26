// FEATURES: libc.inttypes.PRId32 libc.inttypes.PRId64 libc.inttypes.PRIdMAX libc.inttypes.PRIdPTR
// MODE: run
// EXIT: 0
// C23 7.8.1: PRId32/PRId64/PRIdMAX/PRIdPTR on extreme values.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRId32 "\n", (int32_t)(-2147483647 - 1));
  printf("%" PRId32 "\n", (int32_t)2147483647);
  printf("%" PRId64 "\n", (int64_t)(-9223372036854775807LL - 1));
  printf("%" PRId64 "\n", (int64_t)9223372036854775807LL);
  printf("%" PRIdMAX "\n", (intmax_t)-123456789012345LL);
  printf("%" PRIdPTR "\n", (intptr_t)-42);
  return 0;
}
