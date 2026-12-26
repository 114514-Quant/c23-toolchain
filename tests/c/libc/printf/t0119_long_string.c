/* long strings through %s (built with a loop, no huge literals) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  char s[201], b[512];
  int i, r;
  for (i = 0; i < 200; i++)
    s[i] = 'x';
  s[200] = 0;
  r = snprintf(b, sizeof b, "%s", s);
  if (r != 200) return 1;
  if (b[0] != 'x' || b[199] != 'x' || b[200] != 0) return 2;
  r = snprintf(b, sizeof b, "%.50s", s);
  if (r != 50 || b[49] != 'x' || b[50] != 0) return 3;
  r = snprintf(b, sizeof b, "%210s", s);
  if (r != 210 || b[0] != ' ' || b[9] != ' ' || b[10] != 'x' || b[209] != 'x') return 4;
  r = snprintf(b, sizeof b, "%-210s", s);
  if (r != 210 || b[0] != 'x' || b[199] != 'x' || b[200] != ' ' || b[209] != ' ') return 5;
  r = snprintf(b, sizeof b, "%.0s|", s);
  if (r != 1 || b[0] != '|') return 6;
  return 0;
}
