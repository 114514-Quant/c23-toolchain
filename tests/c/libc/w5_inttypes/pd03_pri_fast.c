// FEATURES: libc.inttypes.PRIdFAST32
// MODE: run
// C23 7.8.1: PRIdFAST32 matches int_fast32_t (long on this LP64 target).
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  int_fast32_t a = -1000000;
  int_fast32_t b = 1000000;
  printf("%" PRIdFAST32 "\n", a);
  printf("%" PRIdFAST32 "\n", b);
  return 0;
}
