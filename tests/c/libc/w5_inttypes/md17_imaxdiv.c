// FEATURES: libc.inttypes.imaxdiv libc.inttypes.imaxdiv_t
// MODE: run
// EXIT: 0
// C23 7.8.2.2: imaxdiv returns quot = numer/denom, rem = numer%denom,
// truncating toward zero (sign of rem follows the numerator).
#include <inttypes.h>
#include <stdio.h>
static void show(intmax_t n, intmax_t d) {
  imaxdiv_t r = imaxdiv(n, d);
  printf("%" PRIdMAX " %" PRIdMAX "\n", r.quot, r.rem);
}
int main(void) {
  show(7, 2);
  show(-7, 2);
  show(-7, -2);
  show(0, 5);
  show(9, 3);
  return 0;
}
