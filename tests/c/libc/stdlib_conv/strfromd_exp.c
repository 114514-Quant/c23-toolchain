// FEATURES: libc.stdlib.strfromd
// EXIT: 0
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, 64, "%e", 12345.678);
  if (r != 12 || strcmp(b, "1.234568e+04") != 0) return 1;
  r = strfromd(b, 64, "%g", 1e-5);
  if (r != 5 || strcmp(b, "1e-05") != 0) return 2;
  r = strfromd(b, 64, "%g", 12345.678);
  if (r != 7 || strcmp(b, "12345.7") != 0) return 3;
  r = strfromd(b, 64, "%.17g", 0.1);
  if (r != 19 || strcmp(b, "0.10000000000000001") != 0) return 4;
  return 0;
}
