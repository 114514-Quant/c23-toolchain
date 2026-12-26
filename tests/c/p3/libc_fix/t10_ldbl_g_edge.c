/* PH3-LIBCFIX: %g/%f style selection and precision handling near the limits. */
// FEATURES: libc.stdio.printf libc.float.LDBL_MAX
#include <float.h>
#include <stdio.h>
int main(void) {
  printf("[%Lg]\n", 1e-4L);
  printf("[%Lg]\n", 1e-5L);
  printf("[%#Lg]\n", 1e-4L);
  printf("[%.10Lg]\n", LDBL_MAX);
  printf("[%.2Le]\n", 1e-1000L);
  printf("[%Lf]\n", 1e-4L);
  printf("[%.0Le]\n", LDBL_MAX);
  printf("[%Lg]\n", 1e4900L);
  return 0;
}
