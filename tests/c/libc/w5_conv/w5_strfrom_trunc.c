// FEATURES: libc.stdlib.strfromd
// EXIT: 0
// ORACLE: none
/* C23 7.24.1.2: strfromd writes at most n chars including the NUL;
 * n==0 stores nothing and returns the would-be length. glibc implements
 * strfromd only from 2.40, so the gcc-13/glibc-2.39 oracle cannot
 * compile this test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[8];
  int r;
  memset(b, 'x', sizeof b);
  r = strfromd(b, 3, "%f", 1.5);
  if (r != 8) return 1;
  if (b[0] != '1' || b[1] != '.' || b[2] != '\0') return 2;
  if (b[3] != 'x') return 3; /* rest untouched */
  r = strfromd(b, 0, "%f", 1.5);
  if (r != 8) return 4;
  r = strfromd(b, 1, "%f", 1.5);
  if (r != 8 || b[0] != '\0') return 5;
  return 0;
}
