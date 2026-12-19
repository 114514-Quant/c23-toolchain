/* C23 7.23.6.1: %Lf long double output */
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
  r = snprintf(b, sizeof b, "%Lf", 1.5L);
  if (r != 8 || !eq(b, "1.500000"))
    return 1;
  r = snprintf(b, sizeof b, "%.3Lf", 1.5L);
  if (r != 5 || !eq(b, "1.500"))
    return 2;
  r = snprintf(b, sizeof b, "%.0Lf", 1.5L);
  if (r != 1 || b[0] != '2')
    return 3;
  r = snprintf(b, sizeof b, "%.0Lf", 2.5L);
  if (r != 1 || b[0] != '2')
    return 4;
  r = snprintf(b, sizeof b, "%.0Lf", 0.5L);
  if (r != 1 || b[0] != '0')
    return 5;
  r = snprintf(b, sizeof b, "%.1Lf", 2.25L);
  if (r != 3 || !eq(b, "2.2"))
    return 6;
  r = snprintf(b, sizeof b, "%.1Lf", 2.75L);
  if (r != 3 || !eq(b, "2.8"))
    return 7;
  return 0;
}
