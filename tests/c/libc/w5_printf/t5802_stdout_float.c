/* C23 7.21.6.1: printf float output to stdout */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
int main(void) {
  int r;
  r = printf("%f %f\n", 1.5, -2.25);
  if (r != 19)
    return 1;
  r = printf("%.2f %.2e\n", 3.14159, 12345.6789);
  if (r != 14)
    return 2;
  r = printf("%g %g\n", 0.0001, 123456.0);
  if (r != 14)
    return 3;
  return 0;
}
