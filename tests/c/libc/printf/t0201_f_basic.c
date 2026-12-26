// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i] == a[i]; i++)
    ;
  return a[i] == b[i];
}

int main(void) {
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%f", 1.5);
  if (r != 8 || !eq(b, "1.500000")) return 1;
  r = snprintf(b, sizeof b, "%f", -2.5);
  if (b[0] != '-' || b[1] != '2' || b[2] != '.') return 2;
  r = snprintf(b, sizeof b, "%f", 0.5);
  if (b[0] != '0' || b[1] != '.') return 3;
  r = snprintf(b, sizeof b, "%.3f", 1.5);
  if (r != 5 || !eq(b, "1.500")) return 4;
  r = snprintf(b, sizeof b, "%.0f", 1.5);
  if (r != 1 || b[0] != '2') return 5;
  r = snprintf(b, sizeof b, "%.10f", 1.0 / 8.0);
  if (b[0] != '0' || b[1] != '.') return 6;
  r = snprintf(b, sizeof b, "%20.1f|", 1.5);
  if (r != 21 || b[0] != ' ' || b[17] != '1' || b[18] != '.' || b[19] != '5' || b[20] != '|') return 7;
  r = snprintf(b, sizeof b, "%-20.1f|", 1.5);
  if (r != 21 || b[0] != '1' || b[1] != '.' || b[2] != '5' || b[3] != ' ' || b[20] != '|') return 8;
  r = snprintf(b, sizeof b, "%f", 1e10);
  if (b[0] != '1' || b[1] != '0') return 9;
  r = snprintf(b, sizeof b, "%f", 1e-10);
  if (b[0] != '0' || b[1] != '.') return 10;
  r = snprintf(b, sizeof b, "%f", 0.0);
  if (b[0] != '0' || b[1] != '.') return 11;
  return 0;
}
