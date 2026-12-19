/* C23 7.21.6.1 %d/%i: extreme values, flags, width, precision */
// FEATURES: libc.limits.INT_MIN libc.limits.INT_MAX
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <limits.h>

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
  r = snprintf(b, sizeof b, "%d", INT_MIN);
  if (r != 11 || !eq(b, "-2147483648")) return 1;
  r = snprintf(b, sizeof b, "%d", INT_MAX);
  if (r != 10 || !eq(b, "2147483647")) return 2;
  r = snprintf(b, sizeof b, "%i", 0);
  if (r != 1 || !eq(b, "0")) return 3;
  r = snprintf(b, sizeof b, "%+d", 123);
  if (r != 4 || !eq(b, "+123")) return 4;
  r = snprintf(b, sizeof b, "% d", 123);
  if (r != 4 || !eq(b, " 123")) return 5;
  r = snprintf(b, sizeof b, "%+ d", 123);
  if (r != 4 || !eq(b, "+123")) return 6;
  r = snprintf(b, sizeof b, "%8d", -42);
  if (r != 8 || !eq(b, "     -42")) return 7;
  r = snprintf(b, sizeof b, "%-8d|", -42);
  if (r != 9 || !eq(b, "-42     |")) return 8;
  r = snprintf(b, sizeof b, "%08d", -42);
  if (r != 8 || !eq(b, "-0000042")) return 9;
  r = snprintf(b, sizeof b, "%.10d", -42);
  if (r != 11 || !eq(b, "-0000000042")) return 10;
  r = snprintf(b, sizeof b, "%10.5d", 42);
  if (r != 10 || !eq(b, "     00042")) return 11;
  r = snprintf(b, sizeof b, "%-10.5d|", 42);
  if (r != 11 || !eq(b, "00042     |")) return 12;
  r = snprintf(b, sizeof b, "%+8.3d", -42);
  if (r != 8 || !eq(b, "    -042")) return 13;
  r = snprintf(b, sizeof b, "%+d", 0);
  if (r != 2 || !eq(b, "+0")) return 14;
  r = snprintf(b, sizeof b, "% d", 0);
  if (r != 2 || !eq(b, " 0")) return 15;
  return 0;
}
