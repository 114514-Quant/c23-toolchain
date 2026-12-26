/* C23 7.21.6.1: h length modifier with d, u, o, x */
// FEATURES: libc.stdio.snprintf
// MODE: run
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
  r = snprintf(b, sizeof b, "%hd", (short)-1);
  if (r != 2 || !eq(b, "-1")) return 1;
  r = snprintf(b, sizeof b, "%hd", (short)32767);
  if (r != 5 || !eq(b, "32767")) return 2;
  r = snprintf(b, sizeof b, "%hd", 65536);
  if (r != 1 || !eq(b, "0")) return 3;
  r = snprintf(b, sizeof b, "%hd", -1);
  if (r != 2 || !eq(b, "-1")) return 4;
  r = snprintf(b, sizeof b, "%hu", 65535);
  if (r != 5 || !eq(b, "65535")) return 5;
  r = snprintf(b, sizeof b, "%hu", 65537);
  if (r != 1 || !eq(b, "1")) return 6;
  r = snprintf(b, sizeof b, "%hx", 0x12345);
  if (r != 4 || !eq(b, "2345")) return 7;
  r = snprintf(b, sizeof b, "%ho", 077777);
  if (r != 5 || !eq(b, "77777")) return 8;
  return 0;
}
