/* C23 7.21.6.1: snprintf return value is the untruncated length */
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
  char b[16];
  int r;
  r = snprintf(b, sizeof b, "%d-%s-%c", 123, "xy", 'z');
  if (r != 8 || !eq(b, "123-xy-z")) return 1;
  r = snprintf(b, sizeof b, "%05d", -42);
  if (r != 5 || !eq(b, "-0042")) return 2;
  r = snprintf(b, sizeof b, "%+.3d", 7);
  if (r != 4 || !eq(b, "+007")) return 3;
  r = snprintf(b, sizeof b, "%#x", 255);
  if (r != 4 || !eq(b, "0xff")) return 4;
  r = snprintf(b, sizeof b, "%#o", 8);
  if (r != 3 || !eq(b, "010")) return 5;
  r = snprintf(b, sizeof b, "%%");
  if (r != 1 || !eq(b, "%")) return 6;
  r = snprintf(b, sizeof b, "%d%%", 50);
  if (r != 3 || !eq(b, "50%")) return 7;
  return 0;
}
