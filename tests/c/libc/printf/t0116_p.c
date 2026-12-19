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
  char obj;
  int r, i;
  r = snprintf(b, sizeof b, "%p", (void *)0);
  if (!eq(b, "(nil)")) return 1;
  r = snprintf(b, sizeof b, "%p", (void *)&obj);
  if (r < 3 || b[0] != '0' || b[1] != 'x') return 2;
  for (i = 2; i < r; i++) {
    char c = b[i];
    int ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    if (!ok) return 3;
  }
  r = snprintf(b, sizeof b, "%p", (void *)&obj);
  if (r < 3) return 4;
  return 0;
}
