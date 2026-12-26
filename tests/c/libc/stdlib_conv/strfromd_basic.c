// FEATURES: libc.stdlib.strfromd
// EXIT: 0
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, 64, "%f", 1.5);
  if (r != 8 || strcmp(b, "1.500000") != 0) return 1;
  r = strfromd(b, 64, "%f", -0.25);
  if (r != 9 || strcmp(b, "-0.250000") != 0) return 2;
  r = strfromd(b, 64, "%.0f", 2.5);
  if (r != 1 || strcmp(b, "2") != 0) return 3;   /* ties to even */
  r = 0;
  r = strfromd(b, 64, "%.0f", 3.5);
  if (r != 1 || strcmp(b, "4") != 0) return 4;
  r = strfromd(b, 64, "%f", 0.0);
  if (r != 8 || strcmp(b, "0.000000") != 0) return 5;
  return 0;
}
