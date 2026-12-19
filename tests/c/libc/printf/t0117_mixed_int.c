// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <limits.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i] == a[i]; i++)
    ;
  return a[i] == b[i];
}

int main(void) {
  char b[128];
  int r;
  r = snprintf(b, sizeof b, "[%d] [%s] [%c] [%x]", 42, "str", 'Z', 0xbeef);
  if (r != 21 || !eq(b, "[42] [str] [Z] [beef]")) return 1;
  r = snprintf(b, sizeof b, "%d%s%d", 1, "-", 2);
  if (r != 3 || !eq(b, "1-2")) return 2;
  r = snprintf(b, sizeof b, "INT_MIN=%d INT_MAX=%d", INT_MIN, INT_MAX);
  if (!eq(b, "INT_MIN=-2147483648 INT_MAX=2147483647")) return 3;
  r = snprintf(b, sizeof b, "%u %u", 0u, UINT_MAX);
  if (r != 12 || !eq(b, "0 4294967295")) return 4;
  r = snprintf(b, sizeof b, "%s=%d", "x", -1);
  if (r != 4 || !eq(b, "x=-1")) return 5;
  r = snprintf(b, sizeof b, "%5d|%-5d|%05d", 42, 42, 42);
  if (r != 17 || !eq(b, "   42|42   |00042")) return 6;
  return 0;
}
