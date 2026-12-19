// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; i < 64; i++) {
    if (a[i] != b[i])
      return 0;
    if (a[i] == 0)
      return 1;
  }
  return 0;
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%u", 0u);
  if (r != 1 || !eq(b, "0")) return 1;
  r = snprintf(b, sizeof b, "%u", 42u);
  if (r != 2 || !eq(b, "42")) return 2;
  r = snprintf(b, sizeof b, "%u", 4294967295u);
  if (r != 10 || !eq(b, "4294967295")) return 3;
  r = snprintf(b, sizeof b, "%u", -1);
  if (r != 10 || !eq(b, "4294967295")) return 4;
  r = snprintf(b, sizeof b, "%x", 0xdeadbeefu);
  if (r != 8 || !eq(b, "deadbeef")) return 5;
  r = snprintf(b, sizeof b, "%X", 0xdeadbeefu);
  if (r != 8 || !eq(b, "DEADBEEF")) return 6;
  r = snprintf(b, sizeof b, "%x", 0u);
  if (r != 1 || !eq(b, "0")) return 7;
  r = snprintf(b, sizeof b, "%o", 0777u);
  if (r != 3 || !eq(b, "777")) return 8;
  r = snprintf(b, sizeof b, "%o", -1);
  if (r != 11 || !eq(b, "37777777777")) return 9;
  r = snprintf(b, sizeof b, "%x", -1);
  if (r != 8 || !eq(b, "ffffffff")) return 10;
  r = snprintf(b, sizeof b, "%X", -1);
  if (r != 8 || !eq(b, "FFFFFFFF")) return 11;
  r = snprintf(b, sizeof b, "%x", 0xffffffffu);
  if (r != 8 || !eq(b, "ffffffff")) return 12;
  return 0;
}
