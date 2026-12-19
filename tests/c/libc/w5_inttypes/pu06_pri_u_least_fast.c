// FEATURES: libc.inttypes.PRIuLEAST8 libc.inttypes.PRIuFAST32
// MODE: run
// EXIT: 0
// C23 7.8.1: least/fast width unsigned macros.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  uint_least8_t a = 200;
  uint_fast32_t b = 4000000000u;
  printf("%" PRIuLEAST8 "\n", a);
  printf("%" PRIuFAST32 "\n", b);
  return 0;
}
