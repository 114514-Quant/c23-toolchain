/* C23 7.21.6.1: zero value with zero precision yields no characters */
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
  char b[32];
  int r;
  r = snprintf(b, sizeof b, "%.0d", 0);
  if (r != 0 || !eq(b, "")) return 1;
  r = snprintf(b, sizeof b, "% .0d", 0);
  if (r != 1 || !eq(b, " ")) return 2;
  r = snprintf(b, sizeof b, "%+.0d", 0);
  if (r != 1 || !eq(b, "+")) return 3;
  r = snprintf(b, sizeof b, "%5.0d", 0);
  if (r != 5 || !eq(b, "     ")) return 4;
  r = snprintf(b, sizeof b, "%-5.0d|", 0);
  if (r != 6 || !eq(b, "     |")) return 5;
  r = snprintf(b, sizeof b, "%05.0d", 0);
  if (r != 5 || !eq(b, "     ")) return 6;
  r = snprintf(b, sizeof b, "%.0o", 0u);
  if (r != 0 || !eq(b, "")) return 7;
  r = snprintf(b, sizeof b, "%#.0o", 0u);
  if (r != 1 || !eq(b, "0")) return 8;
  r = snprintf(b, sizeof b, "%.0x", 0u);
  if (r != 0 || !eq(b, "")) return 9;
  r = snprintf(b, sizeof b, "%#.0x", 0u);
  if (r != 0 || !eq(b, "")) return 10;
  r = snprintf(b, sizeof b, "%.0u", 0u);
  if (r != 0 || !eq(b, "")) return 11;
  r = snprintf(b, sizeof b, "%.0b", 0u);
  if (r != 0 || !eq(b, "")) return 12;
  r = snprintf(b, sizeof b, "%.0d", 7);
  if (r != 1 || !eq(b, "7")) return 13;
  return 0;
}
