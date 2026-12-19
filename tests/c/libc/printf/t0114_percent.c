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
  r = snprintf(b, sizeof b, "%%");
  if (r != 1 || !eq(b, "%")) return 1;
  r = snprintf(b, sizeof b, "%%%%");
  if (r != 2 || !eq(b, "%%")) return 2;
  r = snprintf(b, sizeof b, "a%%b");
  if (r != 3 || !eq(b, "a%b")) return 3;
  r = snprintf(b, sizeof b, "%d%%", 7);
  if (r != 2 || !eq(b, "7%")) return 4;
  r = snprintf(b, sizeof b, "%%d");
  if (r != 2 || !eq(b, "%d")) return 5;
  r = snprintf(b, sizeof b, "100%%");
  if (r != 4 || !eq(b, "100%")) return 6;
  r = snprintf(b, sizeof b, "%%-d");
  if (r != 3 || !eq(b, "%-d")) return 7;
  r = snprintf(b, sizeof b, "");
  if (r != 0 || !eq(b, "")) return 8;
  return 0;
}
