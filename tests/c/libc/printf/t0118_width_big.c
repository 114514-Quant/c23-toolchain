/* large widths and precisions */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  char b[512];
  int r, i;
  r = snprintf(b, sizeof b, "%200d|", 7);
  if (r != 201 || b[0] != ' ' || b[199] != '7' || b[200] != '|') return 1;
  r = snprintf(b, sizeof b, "%-200d|", 7);
  if (r != 201 || b[0] != '7' || b[1] != ' ' || b[200] != '|') return 2;
  r = snprintf(b, sizeof b, "%.150d", 7);
  if (r != 150 || b[0] != '0' || b[149] != '7' || b[150] != 0) return 3;
  r = snprintf(b, sizeof b, "%0150x", 0xabcu);
  if (r != 150 || b[0] != '0' || b[147] != 'a') return 4;
  r = snprintf(b, sizeof b, "%100.50f", 1.5);
  if (r != 100 || b[0] != ' ' || b[48] != '1' || b[49] != '.') return 6;
  for (i = 0; i < 48; i++)
    if (b[i] != ' ') return 7;
  return 0;
}
