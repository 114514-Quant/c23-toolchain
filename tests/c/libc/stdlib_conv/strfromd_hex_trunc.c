// FEATURES: libc.stdlib.strfromd
// EXIT: 0
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, 64, "%a", 0.5);
  if (r != 6 || strcmp(b, "0x1p-1") != 0) return 1;
  r = strfromd(b, 64, "%A", 0.5);
  if (r != 6 || strcmp(b, "0X1P-1") != 0) return 2;
  r = strfromd(b, 64, "%a", 0.0);
  if (r != 6 || strcmp(b, "0x0p+0") != 0) return 3;
  r = strfromd(b, 4, "%f", 1.5);
  if (r != 8 || strcmp(b, "1.5") != 0) return 4;   /* truncated to n-1 chars */
  r = 0;
  b[0] = '?';
  r = strfromd(b, 0, "%f", 1.5);
  if (r != 8 || b[0] != '?') return 5;             /* n == 0: nothing written */
  return 0;
}
