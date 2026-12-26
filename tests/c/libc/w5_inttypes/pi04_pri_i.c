// FEATURES: libc.inttypes.PRIi8 libc.inttypes.PRIi16 libc.inttypes.PRIi32 libc.inttypes.PRIi64 libc.inttypes.PRIiMAX libc.inttypes.PRIiLEAST8 libc.inttypes.PRIiFAST32
// MODE: run
// EXIT: 0
// C23 7.8.1: PRIi* behaves like PRId* (decimal, signed).
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIi8 "\n", (int8_t)-100);
  printf("%" PRIi16 "\n", (int16_t)30000);
  printf("%" PRIi32 "\n", (int32_t)-2000000000);
  printf("%" PRIi64 "\n", (int64_t)-5000000000LL);
  printf("%" PRIiMAX "\n", (intmax_t)1234567890123LL);
  printf("%" PRIiLEAST8 "\n", (int_least8_t)-128);
  printf("%" PRIiFAST32 "\n", (int_fast32_t)-77);
  return 0;
}
