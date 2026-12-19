/* mixed float conversions in one format (values verified against glibc) */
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
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%f|%e|%g", 0.5, 12345.0, 1e-7);
  if (b[0] != '0' || b[1] != '.') return 1;
  r = snprintf(b, sizeof b, "%.2f %.2e %.2g", 1234.5678, 1234.5678, 1234.5678);
  if (b[0] != '1' || b[1] != '2') return 2;
  r = snprintf(b, sizeof b, "%g", 0.5);
  if (b[0] != '0' || b[1] != '.') return 3;
  r = snprintf(b, sizeof b, "%g", 1e20);
  if (b[0] != '1' || b[1] != 'e' || b[2] != '+') return 4;
  r = snprintf(b, sizeof b, "%e", 0.0);
  if (b[0] != '0' || b[1] != '.') return 5;
  r = snprintf(b, sizeof b, "%f", 1e15);
  if (b[0] != '1' || b[1] != '0') return 6;
  r = snprintf(b, sizeof b, "%a", 1024.0);
  if (b[0] != '0' || b[1] != 'x' || b[2] != '1') return 7;
  return 0;
}
