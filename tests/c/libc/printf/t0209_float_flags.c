/* float flags, width, zero-padding, * width/precision (values verified against glibc) */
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
  r = snprintf(b, sizeof b, "%+f %+f", 1.5, -1.5);
  if (!eq(b, "+1.500000 -1.500000")) return 1;
  r = snprintf(b, sizeof b, "% f % f", 1.5, -1.5);
  if (!eq(b, " 1.500000 -1.500000")) return 2;
  r = snprintf(b, sizeof b, "%+e % e", 1.5, 1.5);
  if (!eq(b, "+1.500000e+00  1.500000e+00")) return 3;
  r = snprintf(b, sizeof b, "%030.2f", 1.5);
  if (r != 30 || b[0] != '0' || b[26] != '1' || b[27] != '.' || b[28] != '5' || b[29] != '0') return 4;
  r = snprintf(b, sizeof b, "%012.3e", 1.5);
  if (!eq(b, "0001.500e+00")) return 5;
  r = snprintf(b, sizeof b, "%012.3g", 1.5);
  if (!eq(b, "0000000001.5")) return 6;
  r = snprintf(b, sizeof b, "%*.*f|", 10, 2, 1.5);
  if (r != 11 || b[0] != ' ' || b[6] != '1' || b[7] != '.' || b[8] != '5' || b[9] != '0' || b[10] != '|') return 7;
  r = snprintf(b, sizeof b, "%-*.*f|", 10, 2, 1.5);
  if (r != 11 || b[0] != '1' || b[1] != '.' || b[2] != '5' || b[3] != '0' || b[4] != ' ' || b[10] != '|') return 8;
  r = snprintf(b, sizeof b, "%-30.2f|", 1.5);
  if (r != 31 || b[0] != '1' || b[1] != '.' || b[2] != '5' || b[3] != '0' || b[4] != ' ' || b[30] != '|') return 9;
  return 0;
}
