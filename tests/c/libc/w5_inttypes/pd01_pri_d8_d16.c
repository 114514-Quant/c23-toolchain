// FEATURES: libc.inttypes.PRId8 libc.inttypes.PRId16
// MODE: run
// EXIT: 0
// C23 7.8.1: PRId8/PRId16 print the exact-width signed types.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRId8 "\n", (int8_t)-128);
  printf("%" PRId8 "\n", (int8_t)127);
  printf("%" PRId8 "\n", (int8_t)0);
  printf("%" PRId16 "\n", (int16_t)-32768);
  printf("%" PRId16 "\n", (int16_t)32767);
  return 0;
}
