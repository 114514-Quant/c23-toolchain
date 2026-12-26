// FEATURES: libc.stdlib.strfromd
// EXIT: 0
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, 64, "%e", 0.0);
  if (r != 12 || strcmp(b, "0.000000e+00") != 0) return 1;
  r = strfromd(b, 64, "%f", -0.0);
  if (r != 9 || strcmp(b, "-0.000000") != 0) return 2;
  r = strfromd(b, 64, "%f", 1e10);
  if (r != 18 || strcmp(b, "10000000000.000000") != 0) return 3;
  r = strfromd(b, 64, "%f", 123.456);
  if (r != 10 || strcmp(b, "123.456000") != 0) return 4;
  return 0;
}
