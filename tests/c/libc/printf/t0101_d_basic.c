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
  r = snprintf(b, sizeof b, "%d", 0);
  if (r != 1 || !eq(b, "0")) return 1;
  r = snprintf(b, sizeof b, "%d", 7);
  if (r != 1 || !eq(b, "7")) return 2;
  r = snprintf(b, sizeof b, "%d", -7);
  if (r != 2 || !eq(b, "-7")) return 3;
  r = snprintf(b, sizeof b, "%d", 12345);
  if (r != 5 || !eq(b, "12345")) return 4;
  r = snprintf(b, sizeof b, "%d", -12345);
  if (r != 6 || !eq(b, "-12345")) return 5;
  r = snprintf(b, sizeof b, "%d", 2147483647);
  if (r != 10 || !eq(b, "2147483647")) return 6;
  r = snprintf(b, sizeof b, "%d", (-2147483647 - 1));
  if (r != 11 || !eq(b, "-2147483648")) return 7;
  r = snprintf(b, sizeof b, "%i", 42);
  if (r != 2 || !eq(b, "42")) return 8;
  r = snprintf(b, sizeof b, "%i", -42);
  if (r != 3 || !eq(b, "-42")) return 9;
  r = snprintf(b, sizeof b, "%d%d", 1, -2);
  if (r != 3 || !eq(b, "1-2")) return 10;
  return 0;
}
