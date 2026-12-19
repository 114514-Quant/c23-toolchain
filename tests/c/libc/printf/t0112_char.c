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
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%c", 'A');
  if (r != 1 || !eq(b, "A")) return 1;
  r = snprintf(b, sizeof b, "%c", '0');
  if (r != 1 || !eq(b, "0")) return 2;
  r = snprintf(b, sizeof b, "%c", '%');
  if (r != 1 || !eq(b, "%")) return 3;
  r = snprintf(b, sizeof b, "%c", ' ');
  if (r != 1 || !eq(b, " ")) return 4;
  r = snprintf(b, sizeof b, "%5c|", 'A');
  if (r != 6 || !eq(b, "    A|")) return 5;
  r = snprintf(b, sizeof b, "%-5c|", 'A');
  if (r != 6 || !eq(b, "A    |")) return 6;
  r = snprintf(b, sizeof b, "%3c%3c|", 'x', 'y');
  if (r != 7 || !eq(b, "  x  y|")) return 7;
  r = snprintf(b, sizeof b, "%c%c", 'a', 'b');
  if (r != 2 || !eq(b, "ab")) return 8;
  return 0;
}
