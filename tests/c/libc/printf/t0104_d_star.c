// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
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
  r = snprintf(b, sizeof b, "%*d|", 5, 42);
  if (r != 6 || !eq(b, "   42|")) return 1;
  r = snprintf(b, sizeof b, "%-*d|", 5, 42);
  if (r != 6 || !eq(b, "42   |")) return 2;
  r = snprintf(b, sizeof b, "%.*d", 3, 42);
  if (r != 3 || !eq(b, "042")) return 3;
  r = snprintf(b, sizeof b, "%*d|", -5, 42);
  if (r != 6 || !eq(b, "42   |")) return 4;
  r = snprintf(b, sizeof b, "%.*d", -3, 42);
  if (r != 2 || !eq(b, "42")) return 5;
  r = snprintf(b, sizeof b, "%.*s", -2, "abcdef");
  if (r != 6 || !eq(b, "abcdef")) return 6;
  r = snprintf(b, sizeof b, "%*d|", 0, 7);
  if (r != 2 || !eq(b, "7|")) return 7;
  r = snprintf(b, sizeof b, "%.*d", 0, 0);
  if (r != 0 || !eq(b, "")) return 8;
  r = snprintf(b, sizeof b, "%*.*d|", 8, 3, -42);
  if (r != 9 || !eq(b, "    -042|")) return 9;
  r = snprintf(b, sizeof b, "%-*.*d|", 8, 3, -42);
  if (r != 9 || !eq(b, "-042    |")) return 10;
  return 0;
}
