// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  char b[64];
  int r, n, n2;
  short hn;
  long ln;
  r = snprintf(b, sizeof b, "abc%n", &n);
  if (r != 3 || n != 3 || b[0] != 'a' || b[1] != 'b' || b[2] != 'c' || b[3] != 0) return 1;
  r = snprintf(b, sizeof b, "%d abc%n", 12345, &n2);
  if (r != 9 || n2 != 9) return 2;
  r = snprintf(b, sizeof b, "ab%hn", &hn);
  if (r != 2 || hn != 2) return 3;
  r = snprintf(b, sizeof b, "%s%n", "xyz", &n);
  if (r != 3 || n != 3) return 4;
  r = snprintf(b, sizeof b, "%d%n", 0, &n);
  if (r != 1 || n != 1) return 5;
  r = snprintf(b, sizeof b, "a%n", &ln);
  if (r != 1 || ln != 1) return 6;
  return 0;
}
