/* C23 7.21.6.1: sprintf return value and NUL termination */
// FEATURES: libc.stdio.sprintf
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
  r = sprintf(b, "%d", 0);
  if (r != 1 || !eq(b, "0")) return 1;
  r = sprintf(b, "%d", -2147483647 - 1);
  if (r != 11 || !eq(b, "-2147483648")) return 2;
  r = sprintf(b, "%u", 4294967295u);
  if (r != 10 || !eq(b, "4294967295")) return 3;
  r = sprintf(b, "%x", 0xdeadbeefu);
  if (r != 8 || !eq(b, "deadbeef")) return 4;
  r = sprintf(b, "%s|%s", "", "x");
  if (r != 2 || !eq(b, "|x")) return 5;
  r = sprintf(b, "%c%c", 'a', '0');
  if (r != 2 || !eq(b, "a0")) return 6;
  return 0;
}
