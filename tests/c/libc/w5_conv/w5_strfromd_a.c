// FEATURES: libc.stdlib.strfromd
// EXIT: 0
// ORACLE: none
/* C23 7.24.1.2 strfromd: %a hex conversion, minimal digits. glibc
 * implements strfromd only from 2.40, so the gcc-13/glibc-2.39 oracle
 * cannot compile this test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, sizeof b, "%a", 0.5);
  if (r != 6 || strcmp(b, "0x1p-1") != 0) return 1;
  r = strfromd(b, sizeof b, "%a", 1.5);
  if (r != 8 || strcmp(b, "0x1.8p+0") != 0) return 2;
  r = strfromd(b, sizeof b, "%a", 256.0);
  if (r != 6 || strcmp(b, "0x1p+8") != 0) return 3;
  r = strfromd(b, sizeof b, "%.2a", 1.5);
  if (r != 9 || strcmp(b, "0x1.80p+0") != 0) return 4;
  r = strfromd(b, sizeof b, "%a", 0.0);
  if (r != 6 || strcmp(b, "0x0p+0") != 0) return 5;
  return 0;
}
