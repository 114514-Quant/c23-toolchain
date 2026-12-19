// FEATURES: libc.inttypes.imaxabs
// MODE: run
// EXIT: 0
// C23 7.8.2.1: imaxabs returns the absolute value of intmax_t.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIdMAX "\n", imaxabs(0));
  printf("%" PRIdMAX "\n", imaxabs(5));
  printf("%" PRIdMAX "\n", imaxabs(-5));
  printf("%" PRIdMAX "\n", imaxabs(INTMAX_MAX));
  /* INTMAX_MIN itself has no representable absolute value (UB); one below. */
  printf("%" PRIdMAX "\n", imaxabs(-9223372036854775807LL));
  printf("%" PRIdMAX "\n", imaxabs((intmax_t)-123456789012345LL));
  return 0;
}
