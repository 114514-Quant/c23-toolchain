// FEATURES: libc.stdlib.strfromf libc.stdlib.strfroml
// EXIT: 0
/* C23 7.24.1.2: strfromf/strfroml convert float/long double. */
// ORACLE: none
// C23 7.24.1.2 strfromd/strfromf/strfroml; glibc implements them only from
// 2.40, so the gcc-13/glibc-2.39 oracle cannot compile this test.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromf(b, 64, "%f", 0.1f);
  if (r != 8 || strcmp(b, "0.100000") != 0) return 1;
  r = strfroml(b, 64, "%f", 2.5L);
  if (r != 8 || strcmp(b, "2.500000") != 0) return 2;
  r = strfromf(b, 64, "%.1f", 0.25f);
  if (r != 3 || strcmp(b, "0.2") != 0) return 3; /* 0.25 ties to even */
  r = strfroml(b, 64, "%a", 0.5L);
  if (r != 6 || strcmp(b, "0x1p-1") != 0) return 4;
  return 0;
}
