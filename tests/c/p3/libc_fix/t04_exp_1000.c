/* PH3-LIBCFIX: exponents around 999/1000 — the old put_exp printed ':' for
 * the thousands digit of negative exponents ("1e-:00"). */
// FEATURES: libc.stdio.printf
#include <float.h>
#include <stdio.h>
int main(void) {
  printf("[%Le]\n", 1e999L);
  printf("[%Lg]\n", 1e1000L);
  printf("[%Lf]\n", 1e999L);
  printf("[%Le]\n", 1e-999L);
  printf("[%Lg]\n", 1e-1000L);
  printf("[%Lf]\n", 1e-1001L);
  printf("[%.3Le %.3Le]\n", 1e1000L, 1e-1000L);
  return 0;
}
