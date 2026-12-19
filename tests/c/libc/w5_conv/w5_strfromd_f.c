// FEATURES: libc.stdlib.strfromd
// EXIT: 0
// ORACLE: none
/* C23 7.24.1.2 strfromd: %f conversion, round-half-even at the decimal
 * digit level. */
// C23 7.24.1.2 strfromd/strfromf/strfroml; glibc implements them only from
// 2.40, so the gcc-13/glibc-2.39 oracle cannot compile this test.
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
  if (r != 1 || strcmp(b, "2") != 0) return 3; /* ties to even */
  r = 0;
  r = strfromd(b, 64, "%.0f", 3.5);
  if (r != 1 || strcmp(b, "4") != 0) return 4; /* ties to even */
  r = strfromd(b, 64, "%f", 0.0);
  if (r != 8 || strcmp(b, "0.000000") != 0) return 5;
  r = strfromd(b, 64, "%.3f", 2.375);
  if (r != 5 || strcmp(b, "2.375") != 0) return 6; /* exact */
  r = strfromd(b, 64, "%.2f", 2.375);
  if (r != 4 || strcmp(b, "2.38") != 0) return 7; /* tie to even */
  return 0;
}
