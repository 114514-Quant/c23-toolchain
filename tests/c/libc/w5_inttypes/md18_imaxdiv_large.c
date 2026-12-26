// FEATURES: libc.inttypes.imaxdiv
// MODE: run
// EXIT: 0
// C23 7.8.2.2: imaxdiv on large magnitudes. INTMAX_MIN / -1 is not tested: the
// quotient is not representable, so the behavior is undefined (7.8.2.2p2).
#include <inttypes.h>
#include <stdio.h>
static void show(intmax_t n, intmax_t d) {
  imaxdiv_t r = imaxdiv(n, d);
  printf("%" PRIdMAX " %" PRIdMAX "\n", r.quot, r.rem);
}
int main(void) {
  show(9223372036854775807LL, 3);
  show(-9223372036854775807LL - 1, 2);
  show(1000000000000000000LL, -7);
  return 0;
}
