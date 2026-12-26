// FEATURES: libc.inttypes.SCNdLEAST8 libc.inttypes.SCNuFAST32
// MODE: run
// EXIT: 0
// C23 7.8.1: least/fast width scanf macros.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  int_least8_t a;
  uint_fast32_t b;
  int n = sscanf("-100 4000000000", "%" SCNdLEAST8 " %" SCNuFAST32, &a, &b);
  printf("n=%d\n", n);
  printf("%" PRIdLEAST8 " %" PRIuFAST32 "\n", a, b);
  return 0;
}
