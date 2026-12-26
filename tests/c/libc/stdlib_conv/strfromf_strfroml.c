// FEATURES: libc.stdlib.strfromf libc.stdlib.strfroml
// EXIT: 0
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromf(b, 64, "%f", 1.5f);
  if (r != 8 || strcmp(b, "1.500000") != 0) return 1;
  r = strfromf(b, 64, "%e", 12345.678f);
  if (r != 12 || strcmp(b, "1.234568e+04") != 0) return 2;
  r = strfroml(b, 64, "%f", 1.5L);
  if (r != 8 || strcmp(b, "1.500000") != 0) return 3;
  r = strfroml(b, 64, "%g", 0.0001L);
  if (r != 6 || strcmp(b, "0.0001") != 0) return 4;
  return 0;
}
