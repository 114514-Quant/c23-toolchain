/* PH3-LIBCFIX: %a/%A of long doubles near the exponent limits (hex exponents
 * are written by a separate routine; regression guard). */
// FEATURES: libc.stdio.printf libc.float.LDBL_MIN libc.float.LDBL_TRUE_MIN
#include <float.h>
#include <stdio.h>
int main(void) {
  printf("[%La]\n", LDBL_MIN);
  printf("[%La]\n", LDBL_MAX);
  printf("[%La]\n", LDBL_TRUE_MIN);
  printf("[%La]\n", 1e-4000L);
  printf("[%La]\n", 1e4000L);
  printf("[%La]\n", 1.5L);
  printf("[%La]\n", 0.5L);
  printf("[%La]\n", -0.0L);
  return 0;
}
