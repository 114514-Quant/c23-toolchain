/* C23 7.21.6.1: * width and * precision, including negative values */
// FEATURES: libc.limits.INT_MIN libc.limits.INT_MAX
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
  r = snprintf(b, sizeof b, "%*d", 8, 42);
  if (r != 8 || !eq(b, "      42")) return 1;
  r = snprintf(b, sizeof b, "%*d|", -8, 42);
  if (r != 9 || !eq(b, "42      |")) return 2;
  r = snprintf(b, sizeof b, "%.*s", 3, "hello");
  if (r != 3 || !eq(b, "hel")) return 3;
  r = snprintf(b, sizeof b, "%*.*d", 10, 5, -42);
  if (r != 10 || !eq(b, "    -00042")) return 4;
  r = snprintf(b, sizeof b, "%.*d", -3, 42);
  if (r != 2 || !eq(b, "42")) return 5;
  r = snprintf(b, sizeof b, "%.*s", -3, "hello");
  if (r != 5 || !eq(b, "hello")) return 6;
  r = snprintf(b, sizeof b, "%5.10d", 42);
  if (r != 10 || !eq(b, "0000000042")) return 7;
  r = snprintf(b, sizeof b, "%2d", 12345);
  if (r != 5 || !eq(b, "12345")) return 8;
  r = snprintf(b, sizeof b, "%.*d", 0, 0);
  if (r != 0 || !eq(b, "")) return 9;
    r = snprintf(b, sizeof b, "%*d", 4, -1);
  if (r != 4 || !eq(b, "  -1")) return 10;
  return 0;
}
