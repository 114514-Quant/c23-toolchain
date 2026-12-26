/* PH3-LIBCFIX: LDBL_TRUE_MIN (exponent -4951) and subnormal long doubles. */
// FEATURES: libc.stdio.printf libc.float.LDBL_TRUE_MIN
#include <float.h>
#include <stdio.h>
int main(void) {
  printf("[%Le]\n", LDBL_TRUE_MIN);
  printf("[%Lg]\n", LDBL_TRUE_MIN);
  printf("[%Lf]\n", LDBL_TRUE_MIN);
  printf("[%.15Le]\n", LDBL_TRUE_MIN);
  printf("[%Le]\n", 1e-4950L);
  printf("[%Lg]\n", 1e-4950L);
  printf("[%La]\n", LDBL_TRUE_MIN);
  return 0;
}
