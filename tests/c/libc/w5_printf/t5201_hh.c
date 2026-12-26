/* C23 7.21.6.1: hh length modifier with d, u, o, x, X */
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
  r = snprintf(b, sizeof b, "%hhd", (signed char)-1);
  if (r != 2 || !eq(b, "-1")) return 1;
  r = snprintf(b, sizeof b, "%hhd", (signed char)127);
  if (r != 3 || !eq(b, "127")) return 2;
  r = snprintf(b, sizeof b, "%hhd", (signed char)128);
  if (r != 4 || !eq(b, "-128")) return 3;
  r = snprintf(b, sizeof b, "%hhu", 300);
  if (r != 2 || !eq(b, "44")) return 4;
  r = snprintf(b, sizeof b, "%hhx", 0x1ff);
  if (r != 2 || !eq(b, "ff")) return 5;
  r = snprintf(b, sizeof b, "%hhX", 0x1ff);
  if (r != 2 || !eq(b, "FF")) return 6;
  r = snprintf(b, sizeof b, "%hho", 0400);
  if (r != 1 || !eq(b, "0")) return 7;
  r = snprintf(b, sizeof b, "%hhu", 255);
  if (r != 3 || !eq(b, "255")) return 8;
  r = snprintf(b, sizeof b, "%hhu", 256);
  if (r != 1 || !eq(b, "0")) return 9;
  return 0;
}
