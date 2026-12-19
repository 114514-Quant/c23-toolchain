/* C23 7.23.6.1: %f with large values and zero precision */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%.0f", 1e15);
  if (r != 16) return 1;
  r = snprintf(b, sizeof b, "%.1f", 1e16);
  if (r != 19) return 2;
  r = snprintf(b, sizeof b, "%f", 1e15);
  if (r != 23) return 3;
  r = snprintf(b, sizeof b, "%.2f", 9.999);
  if (r != 5) return 4;
  r = snprintf(b, sizeof b, "%.2f", 0.999);
  if (r != 4) return 5;
  r = snprintf(b, sizeof b, "%.1f", 9.99);
  if (r != 4) return 6;
  r = snprintf(b, sizeof b, "%.0f", 999.5);
  if (r != 4) return 7;
  r = snprintf(b, sizeof b, "%.0f", 1000.5);
  if (r != 4) return 8;
  r = snprintf(b, sizeof b, "%.0f", 1001.5);
  if (r != 4) return 9;
  r = snprintf(b, sizeof b, "%20.0f", 1.5);
  if (r != 20) return 10;
  return 0;
}
