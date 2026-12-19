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
  r = snprintf(b, sizeof b, "%hd", 70000);
  if (r != 4 || !eq(b, "4464")) return 1;
  r = snprintf(b, sizeof b, "%hd", 32767);
  if (r != 5 || !eq(b, "32767")) return 2;
  r = snprintf(b, sizeof b, "%hd", -1);
  if (r != 2 || !eq(b, "-1")) return 3;
  r = snprintf(b, sizeof b, "%hu", -1);
  if (r != 5 || !eq(b, "65535")) return 4;
  r = snprintf(b, sizeof b, "%hu", 65535);
  if (r != 5 || !eq(b, "65535")) return 5;
  r = snprintf(b, sizeof b, "%hx", 70000);
  if (r != 4 || !eq(b, "1170")) return 6;
  r = snprintf(b, sizeof b, "%hX", 0x1234);
  if (r != 4 || !eq(b, "1234")) return 7;
  r = snprintf(b, sizeof b, "%ho", 0644);
  if (r != 3 || !eq(b, "644")) return 8;
  r = snprintf(b, sizeof b, "%hd", 32768);
  if (r != 6 || !eq(b, "-32768")) return 9;
  return 0;
}
