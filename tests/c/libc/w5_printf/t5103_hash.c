/* C23 7.21.6.1: # flag with o, x, X conversions */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}


int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%#x", 0u);
  if (r != 1 || !eq(b, "0")) return 1;
  r = snprintf(b, sizeof b, "%#x", 0xabcu);
  if (r != 5 || !eq(b, "0xabc")) return 2;
  r = snprintf(b, sizeof b, "%#X", 0xabcu);
  if (r != 5 || !eq(b, "0XABC")) return 3;
  r = snprintf(b, sizeof b, "%#o", 8u);
  if (r != 3 || !eq(b, "010")) return 4;
  r = snprintf(b, sizeof b, "%#o", 0u);
  if (r != 1 || !eq(b, "0")) return 5;
  r = snprintf(b, sizeof b, "%#8.6x", 0x1abu);
  if (r != 8 || !eq(b, "0x0001ab")) return 6;
  r = snprintf(b, sizeof b, "%#-10x|", 0x1abu);
  if (r != 11 || !eq(b, "0x1ab     |")) return 7;
  r = snprintf(b, sizeof b, "%#x", 0xffffffffu);
  if (r != 10 || !eq(b, "0xffffffff")) return 8;
  r = snprintf(b, sizeof b, "%#o", 0777u);
  if (r != 4 || !eq(b, "0777")) return 9;
  r = snprintf(b, sizeof b, "%#X", 0u);
  if (r != 1 || !eq(b, "0")) return 10;
  return 0;
}
