// FEATURES: libc.inttypes.PRIxPTR libc.inttypes.PRIuPTR libc.inttypes.PRIdPTR libc.inttypes.PRIoPTR
// MODE: run
// EXIT: 0
// C23 7.8.1: PRI*PTR macros match intptr_t/uintptr_t (long here).
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  uintptr_t u = 255;
  intptr_t s = -42;
  printf("%" PRIxPTR "\n", u);
  printf("%" PRIuPTR "\n", u);
  printf("%" PRIdPTR "\n", s);
  printf("%" PRIoPTR "\n", u);
  return 0;
}
