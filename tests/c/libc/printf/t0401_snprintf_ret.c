/* snprintf return value and truncation semantics (C23 7.21.6.5) */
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
  char b[64];
  int r;
  r = snprintf(b, 5, "%d", 123456);
  if (r != 6 || !eq(b, "1234")) return 1;
  r = snprintf(b, 1, "%d", 123456);
  if (r != 6 || b[0] != 0) return 2;
  r = snprintf(0, 0, "%d", 123456);
  if (r != 6) return 3;
  r = snprintf(b, sizeof b, "%d", 123456);
  if (r != 6 || !eq(b, "123456")) return 4;
  r = snprintf(b, 3, "%s", "abcdef");
  if (r != 6 || !eq(b, "ab")) return 5;
  r = snprintf(b, 7, "%d", 123456);
  if (r != 6 || !eq(b, "123456")) return 6;
  r = snprintf(b, 8, "%d", 123456);
  if (r != 6 || !eq(b, "123456")) return 7;
  r = snprintf(b, sizeof b, "");
  if (r != 0 || b[0] != 0) return 8;
  r = snprintf(b, 0, "never written");
  if (r != 13) return 9;
  return 0;
}
