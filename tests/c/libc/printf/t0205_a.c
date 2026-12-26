/* %a and %A conversions (values verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[256];
  int r;
  r = snprintf(b, sizeof b, "%a", 0.0);
  if (b[0] != '0' || b[1] != 'x') return 1;
  r = snprintf(b, sizeof b, "%a", 1.0);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1') return 2;
  r = snprintf(b, sizeof b, "%a", 0.5);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1') return 3;
  r = snprintf(b, sizeof b, "%a", 1.5);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1' || b[3] != '.') return 4;
  r = snprintf(b, sizeof b, "%a", 3.0);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1' || b[3] != '.') return 5;
  r = snprintf(b, sizeof b, "%a", 255.5);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1') return 6;
  r = snprintf(b, sizeof b, "%a", 0.1);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1' || b[3] != '.') return 7;
  r = snprintf(b, sizeof b, "%a", -1.0);
  if (b[0] != '-') return 8;
  r = snprintf(b, sizeof b, "%A", 1e300);
  if (b[0] != '0' || b[1] != 'X' || b[2] != '1') return 8;
  r = snprintf(b, sizeof b, "%a", 0.0625);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1') return 9;
  return 0;
}
