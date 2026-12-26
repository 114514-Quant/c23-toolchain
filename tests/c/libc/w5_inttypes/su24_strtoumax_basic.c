// FEATURES: libc.inttypes.strtoumax
// MODE: run
// EXIT: 0
// C23 7.8.1.5: strtoumax converts to uintmax_t; a leading minus negates the
// magnitude modulo 2^64.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  printf("%" PRIuMAX "\n", strtoumax("42", &e, 10));
  printf("%" PRIuMAX "\n", strtoumax("-1", &e, 10));
  printf("%" PRIuMAX "\n", strtoumax("18446744073709551615", &e, 10));
  printf("%" PRIuMAX "\n", strtoumax("0x10", &e, 16));
  printf("%" PRIuMAX "\n", strtoumax("0", &e, 10));
  return 0;
}
