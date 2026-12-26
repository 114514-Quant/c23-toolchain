/* negative zero and signed zero handling (values verified against glibc) */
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
  double nz = -0.0;
  double z = 0.0;
  r = snprintf(b, sizeof b, "%f", nz);
  if (b[0] != '-' || b[1] != '0') return 1;
  r = 0;
  r = snprintf(b, sizeof b, "%e", nz);
  if (b[0] != '-') return 2;
  r = snprintf(b, sizeof b, "%g", nz);
  if (b[0] != '-') return 3;
  r = snprintf(b, sizeof b, "%a", nz);
  if (b[0] != '-') return 4;
  r = snprintf(b, sizeof b, "%f %e %g", z, z, z);
  if (b[0] != '0' || b[1] != '.') return 5;
  r = snprintf(b, sizeof b, "%F %E %G", z, z, z);
  if (b[0] != '0' || b[1] != '.') return 6;
  r = snprintf(b, sizeof b, "%+.1f", nz);
  if (b[0] != '-' || b[1] != '0' || b[2] != '.' || b[3] != '0') return 7;
  return 0;
}
