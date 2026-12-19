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
  r = snprintf(b, sizeof b, "%-8d|", 42);
  if (r != 9 || !eq(b, "42      |")) return 1;
  r = snprintf(b, sizeof b, "%+d", 42);
  if (r != 3 || !eq(b, "+42")) return 2;
  r = snprintf(b, sizeof b, "%+d", -42);
  if (r != 3 || !eq(b, "-42")) return 3;
  r = snprintf(b, sizeof b, "% d", 42);
  if (r != 3 || !eq(b, " 42")) return 4;
  r = snprintf(b, sizeof b, "% d", -42);
  if (r != 3 || !eq(b, "-42")) return 5;
  r = snprintf(b, sizeof b, "%08d", 42);
  if (r != 8 || !eq(b, "00000042")) return 6;
  r = snprintf(b, sizeof b, "%08d", -42);
  if (r != 8 || !eq(b, "-0000042")) return 7;
  r = snprintf(b, sizeof b, "%-+8d|", 42);
  if (r != 9 || !eq(b, "+42     |")) return 8;
  r = snprintf(b, sizeof b, "%+08d", 42);
  if (r != 8 || !eq(b, "+0000042")) return 9;
  r = snprintf(b, sizeof b, "% 08d", 42);
  if (r != 8 || !eq(b, " 0000042")) return 10;
  r = snprintf(b, sizeof b, "%-08d|", 42);
  if (r != 9 || !eq(b, "42      |")) return 11;
  r = snprintf(b, sizeof b, "%+d", 0);
  if (r != 2 || !eq(b, "+0")) return 12;
  r = snprintf(b, sizeof b, "% d", 0);
  if (r != 2 || !eq(b, " 0")) return 13;
  return 0;
}
