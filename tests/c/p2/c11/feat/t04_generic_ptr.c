// FEATURES: lang.expr.generic lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Distinct pointer types select distinct associations.
#include <stdio.h>
int main(void) {
  int *ip = 0;
  double *dp = 0;
  printf("%d %d\n", _Generic(ip, int *: 1, double *: 2),
         _Generic(dp, int *: 1, double *: 2));
  return 0;
}

