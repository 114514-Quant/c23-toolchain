/* C23 7.23.6.1: %a hex float output */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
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
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%a", 1.0);
  if (r != 6 || !eq(b, "0x1p+0"))
    return 1;
  r = snprintf(b, sizeof b, "%a", 2.0);
  if (r != 6 || !eq(b, "0x1p+1"))
    return 2;
  r = snprintf(b, sizeof b, "%a", 0.5);
  if (r != 6 || !eq(b, "0x1p-1"))
    return 3;
  r = snprintf(b, sizeof b, "%A", 1.0);
  if (r != 6 || !eq(b, "0X1P+0"))
    return 4;
  r = snprintf(b, sizeof b, "%a", 0.0);
  if (r != 6 || !eq(b, "0x0p+0"))
    return 5;
  r = snprintf(b, sizeof b, "%a", 8.0);
  if (r != 6 || !eq(b, "0x1p+3"))
    return 6;
  r = snprintf(b, sizeof b, "%a", 3.0);
  if (r != 8 || !eq(b, "0x1.8p+1"))
    return 7;
  return 0;
}
