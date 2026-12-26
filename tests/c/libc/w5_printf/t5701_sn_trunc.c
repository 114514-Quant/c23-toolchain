/* C23 7.21.6.1: snprintf truncation and return value */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}

int main(void) {
  char b[8];
  int r;
  memset(b, 'x', sizeof b);
  r = snprintf(b, 4, "%d", 123456);
  if (r != 6) return 1;
  if (b[0] != '1' || b[1] != '2' || b[2] != '3' || b[3] != 0) return 2;
  if (b[4] != 'x' || b[5] != 'x' || b[6] != 'x' || b[7] != 'x') return 3;
  r = snprintf(b, 0, "%d", 42);
  if (r != 2) return 4;
  r = snprintf(b, 1, "%d", 42);
  if (r != 2) return 5;
  if (b[0] != 0) return 6;
  r = snprintf(b, sizeof b, "%s", "abc");
  if (r != 3 || !eq(b, "abc")) return 7;
  r = snprintf(b, 0, "%s", "");
  if (r != 0) return 8;
  return 0;
}
