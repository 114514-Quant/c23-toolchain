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
  r = snprintf(b, sizeof b, "%s", "hi");
  if (r != 2 || !eq(b, "hi")) return 1;
  r = snprintf(b, sizeof b, "%s", "");
  if (r != 0 || !eq(b, "")) return 2;
  r = snprintf(b, sizeof b, "%10s|", "hi");
  if (r != 11 || !eq(b, "        hi|")) return 3;
  r = snprintf(b, sizeof b, "%-10s|", "hi");
  if (r != 11 || !eq(b, "hi        |")) return 4;
  r = snprintf(b, sizeof b, "%.1s", "hi");
  if (r != 1 || !eq(b, "h")) return 5;
  r = snprintf(b, sizeof b, "%.0s|", "hi");
  if (r != 1 || !eq(b, "|")) return 6;
  r = snprintf(b, sizeof b, "%10.3s|", "abcdef");
  if (r != 11 || !eq(b, "       abc|")) return 7;
  r = snprintf(b, sizeof b, "%-10.3s|", "abcdef");
  if (r != 11 || !eq(b, "abc       |")) return 8;
  r = snprintf(b, sizeof b, "%.10s", "hi");
  if (r != 2 || !eq(b, "hi")) return 9;
  r = snprintf(b, sizeof b, "%1s", "hi");
  if (r != 2 || !eq(b, "hi")) return 10;
  r = snprintf(b, sizeof b, "%5.2s|", "abcdef");
  if (r != 6 || !eq(b, "   ab|")) return 11;
  return 0;
}
